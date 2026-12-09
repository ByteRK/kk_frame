#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
PNG 批量压缩工具（默认无损，可选有损）
======================================

默认（无损）—— 像素完全不变，可反复运行，不会劣化:
    ① Alpha 收敛   alpha 全为 255 的 RGBA/LA → RGB/L；P+tRNS 全不透明 → 去掉 tRNS
    ② oxipng 重编码 过滤器穷举 + deflate 调参 + strip 安全元数据（无损主力）
    ③ 只有变小才替换，写入走 tmp + os.replace 原子落地

有损（--lossy）—— 在无损结果之上再叠加，需要显式开启:
    ④ pngquant 调色板量化（--quality，默认 92-97；低于下限自动放弃该图）
    ⑤ oxipng 再收一遍（无损，通常还能白拿 2%~5%）
    帧序列目录默认同样处理；若担心逐帧量化造成闪烁，加 --no-lossy-anim 跳过

安全约束:
    - APNG（含 acTL）整张跳过，避免被压成单帧
    - 16 位图只走 oxipng，不经过 Pillow，避免被静默降成 8 位
    - 有损模式遇到已经是调色板图的文件跳过 pngquant，避免二次量化级联劣化
    - Pillow 重编码时回写 sRGB/gAMA/cHRM/pHYs/iCCP，不丢色彩管理块

用法:
    python3 script/png_compress.py res                       # 无损（默认）
    python3 script/png_compress.py res --dry-run             # 只统计，不改文件
    python3 script/png_compress.py res --lossy               # 叠加有损
    python3 script/png_compress.py res --lossy --quality 80-95
    python3 script/png_compress.py res --lossy --no-lossy-anim   # 帧序列保持无损
    python3 script/png_compress.py res --backup --verify     # 备份 + 逐像素校验
    python3 script/png_compress.py a.png b.png res           # 目录和文件可混用

依赖:
    Pillow       必需    pip install pillow
    pyoxipng     强烈建议 pip install pyoxipng      （缺失时退化为 Pillow 重编码，收益大减）
    pngquant     可选    pip install pngquant-cli  （仅 --lossy 需要）
"""

from __future__ import annotations

import argparse
import math
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import threading
import time
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path
from typing import Dict, List, Optional, Tuple

try:
    from PIL import Image, PngImagePlugin
except ImportError:  # pragma: no cover
    sys.exit("错误: 需要 Pillow 库，请运行: pip install pillow")

try:
    import oxipng  # type: ignore
except ImportError:  # pragma: no cover
    oxipng = None


# ---------------------------------------------------------------------------
# 配置常量
# ---------------------------------------------------------------------------
PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
DEFAULT_QUALITY = "92-97"           # pngquant 质量区间
DEFAULT_LEVEL = 4                   # oxipng 优化级别 0-6
MIN_SEQ_FRAMES = 8                  # 同目录同前缀编号达到该数量即视为帧序列
SEQ_RE = re.compile(r"^(?P<prefix>.*?)(?P<index>\d{2,4})\.png$", re.IGNORECASE)
TMP_PREFIX = ".pngc-"
RC_PNGQUANT_OK = 0
RC_PNGQUANT_LOW_QUALITY = 99        # pngquant: 低于 --quality 下限，不写输出


# ---------------------------------------------------------------------------
# 基础工具
# ---------------------------------------------------------------------------
def fmt_size(num_bytes: float) -> str:
    """人类可读的文件大小。"""
    for unit in ("B", "KB", "MB", "GB"):
        if abs(num_bytes) < 1024:
            return f"{num_bytes:.1f} {unit}"
        num_bytes /= 1024
    return f"{num_bytes:.1f} TB"


def is_png(filepath: Path) -> bool:
    """通过文件头魔数判断是否为 PNG（不依赖扩展名）。"""
    try:
        with open(filepath, "rb") as f:
            return f.read(8) == PNG_SIGNATURE
    except OSError:
        return False


def png_meta(filepath: Path) -> Tuple[int, int, bool]:
    """
    读取 PNG 关键信息，返回 (位深, 颜色类型, 是否 APNG)。
    只解析到 IDAT 之前，开销极小；解析失败按 8 位 RGBA/非 APNG 处理。
    """
    bit_depth, color_type, apng = 8, 6, False
    try:
        with open(filepath, "rb") as f:
            head = f.read(33)
            if len(head) < 33:
                return bit_depth, color_type, apng
            bit_depth, color_type = head[24], head[25]
            f.seek(8)
            while True:
                raw = f.read(8)
                if len(raw) < 8:
                    break
                length = struct.unpack(">I", raw[:4])[0]
                ctype = raw[4:8]
                if ctype == b"acTL":
                    apng = True
                    break
                if ctype in (b"IDAT", b"IEND"):
                    break
                f.seek(length + 4, os.SEEK_CUR)
    except (OSError, struct.error):
        pass
    return bit_depth, color_type, apng


def find_pngquant() -> Optional[str]:
    """
    按优先级查找 pngquant：
      1. PyInstaller 单文件二进制的解包目录（sys._MEIPASS，pngquant 随包携带）
      2. 当前解释器/可执行文件同级目录（venv/bin/pngquant）
      3. 系统 PATH
    """
    candidates = []
    bundle = getattr(sys, "_MEIPASS", None)
    if bundle:
        candidates.append(Path(bundle) / "pngquant")
    candidates.append(Path(sys.executable).parent / "pngquant")
    for cand in candidates:
        if cand.is_file():
            return str(cand)
    return shutil.which("pngquant")


def pngquant_available() -> bool:
    path = find_pngquant()
    if not path:
        return False
    try:
        subprocess.run([path, "--version"], stdout=subprocess.DEVNULL,
                       stderr=subprocess.DEVNULL, check=True)
        return True
    except (OSError, subprocess.CalledProcessError):
        return False


_SEQ_LOCK = threading.Lock()


def is_frame_sequence(filepath: Path, cache: Dict[str, bool]) -> bool:
    """
    目录内是否存在 >= MIN_SEQ_FRAMES 张同前缀的编号图（001.png/002.png/...）。
    命中则认为整个目录是帧序列动画。结果按目录缓存（多线程安全）。
    """
    key = str(filepath.parent)
    if key not in cache:
        with _SEQ_LOCK:
            if key not in cache:
                groups: Dict[str, int] = {}
                try:
                    for entry in filepath.parent.iterdir():
                        if not entry.is_file() or entry.suffix.lower() != ".png":
                            continue
                        m = SEQ_RE.match(entry.name)
                        if m:
                            groups[m.group("prefix")] = groups.get(m.group("prefix"), 0) + 1
                except OSError:
                    pass
                cache[key] = any(count >= MIN_SEQ_FRAMES for count in groups.values())
    return cache[key]


# ---------------------------------------------------------------------------
# 无损阶段
# ---------------------------------------------------------------------------
def strip_alpha(img: "Image.Image") -> Tuple["Image.Image", Optional[str]]:
    """
    无损去掉全不透明的 alpha 通道。
    返回 (图像, 说明)；不需要处理时说明为 None。
    """
    if img.mode in ("RGBA", "LA"):
        if img.getchannel("A").getextrema() == (255, 255):
            target = "RGB" if img.mode == "RGBA" else "L"
            return img.convert(target), f"{img.mode}→{target}(alpha全不透明)"
    if img.mode == "P":
        trans = img.info.get("transparency")
        # int 表示"唯一全透明的调色板索引"（PNG 单索引 tRNS），是索引不是 alpha 值，
        # 绝不能当成 alpha 全 255 删掉；只有字节表且全部 255 才代表真的全不透明。
        if isinstance(trans, (bytes, bytearray)) and trans and all(v == 255 for v in trans):
            clone = img.copy()
            clone.info.pop("transparency", None)
            return clone, "P:去掉全不透明tRNS"
    return img, None


def save_png(img: "Image.Image", path: Path, *, optimize: bool = True,
             source_info: Optional[dict] = None) -> None:
    """
    用 Pillow 保存 PNG，并尽量把源图的关键辅助块回写（sRGB/gAMA/cHRM/pHYs/iCCP）。
    默认的 Pillow 重存只写 IHDR/IDAT/IEND，会丢色彩管理信息——这会改变下游
    pngquant 的误差度量，并在最终文件里丢失 sRGB/gAMA/pHYs。这里显式带过去。
    """
    src = source_info if source_info is not None else img.info
    kwargs: dict = {"format": "PNG", "optimize": optimize}
    pnginfo = PngImagePlugin.PngInfo()

    icc = src.get("icc_profile")
    if icc:
        kwargs["icc_profile"] = icc
    else:
        if src.get("srgb") is not None:
            pnginfo.add(b"sRGB", bytes([int(src["srgb"]) & 0xFF]))
        if src.get("chromaticity"):
            pnginfo.add(b"cHRM", b"".join(
                struct.pack(">I", int(v * 100000 + 0.5)) for v in src["chromaticity"]))
        if src.get("gamma") is not None:
            pnginfo.add(b"gAMA", struct.pack(">I", int(float(src["gamma"]) * 100000 + 0.5)))
    if src.get("dpi"):
        kwargs["dpi"] = src["dpi"]  # pHYs 只走 dpi 参数，pnginfo 不会写入 pHYs

    if pnginfo.chunks:
        kwargs["pnginfo"] = pnginfo
    img.save(path, **kwargs)


def oxipng_optimize(filepath: Path, level: int) -> None:
    """原地跑 oxipng。旧版 pyoxipng 没有 StripChunks 时退化为不带 strip。"""
    if oxipng is None:
        raise RuntimeError("缺少 pyoxipng")
    try:
        oxipng.optimize(str(filepath), str(filepath), level=level,
                        strip=oxipng.StripChunks.safe())
    except AttributeError:
        oxipng.optimize(str(filepath), str(filepath), level=level)


# ---------------------------------------------------------------------------
# 有损阶段
# ---------------------------------------------------------------------------
def already_palettized(img: "Image.Image") -> bool:
    """已经是 <=256 色调色板图：再量化只会级联劣化，直接跳过。"""
    if img.mode != "P":
        return False
    palette = img.getpalette() or []
    return 0 < len(palette) // 3 <= 256


def run_pngquant(src: Path, dst: Path, quality: str, dither: bool) -> int:
    """调用 pngquant，返回它的退出码。"""
    exe = find_pngquant() or "pngquant"
    cmd = [exe, "--quality", quality, "--speed", "1", "--force",
           "--output", str(dst), str(src)]
    if not dither:
        cmd.insert(1, "--nofs")
    try:
        return subprocess.run(cmd, stdout=subprocess.DEVNULL,
                              stderr=subprocess.PIPE).returncode
    except OSError:
        return -1


# ---------------------------------------------------------------------------
# 单文件处理
# ---------------------------------------------------------------------------
def process_one(filepath: Path, rel: str, backup: Optional[Path],
                opt: argparse.Namespace, seq_cache: Dict[str, bool]) -> dict:
    result = {
        "path": filepath,
        "rel": rel,
        "backup": backup,
        "original": 0,
        "compressed": 0,
        "stages": [],
        "error": None,
        "skipped": None,
        "anim": False,
        "lossy": False,
    }
    tmp: Optional[Path] = None
    try:
        original_size = filepath.stat().st_size
        result["original"] = original_size
        bit_depth, color_type, apng = png_meta(filepath)

        if apng:
            result["skipped"] = "APNG跳过(避免丢帧)"
            result["compressed"] = original_size
            return result

        # 工作副本：正常模式放在源文件同目录（os.replace 才是原子重命名）；
        # dry-run 放系统临时目录，保证对目标目录只读。
        work_dir = tempfile.gettempdir() if opt.dry_run else str(filepath.parent)
        fd, tmp_name = tempfile.mkstemp(prefix=TMP_PREFIX, suffix=".png", dir=work_dir)
        os.close(fd)
        tmp = Path(tmp_name)
        shutil.copy2(filepath, tmp)

        img = None
        # ① Alpha 收敛（只处理 8 位图；16 位交给 oxipng，避免降位深）。
        #    无损模式下 L/RGB 没有可剥离的 alpha，且 oxipng 在时无需 Pillow 参与，
        #    直接跳过解码，省掉整图读入。
        need_open = bit_depth == 8 and (opt.lossy or oxipng is None or color_type in (3, 4, 6))
        if need_open:
            img = Image.open(filepath)
            img.load()
            stripped, note = strip_alpha(img)
            if note:
                save_png(stripped, tmp, optimize=True, source_info=img.info)
                result["stages"].append(note)

        # ② oxipng（无损主力）；没有 pyoxipng 时退化为 Pillow 重编码
        if oxipng is not None:
            oxipng_optimize(tmp, opt.level)
            result["stages"].append(f"oxipng(L{opt.level})")
        elif img is not None and not result["stages"]:
            save_png(img, tmp, optimize=True)
            result["stages"].append("pillow-opt(无oxipng)")

        # ④ 有损：pngquant + oxipng 收尾（帧序列默认同样处理，--no-lossy-anim 可跳过）
        if opt.lossy and opt.pngquant and img is not None:
            is_seq = is_frame_sequence(filepath, seq_cache)
            result["anim"] = is_seq
            if is_seq and opt.no_lossy_anim:
                result["stages"].append("帧序列→跳过有损")
            elif already_palettized(img):
                result["stages"].append("已量化→跳过有损")
            else:
                fd, out_name = tempfile.mkstemp(prefix=TMP_PREFIX, suffix=".q.png",
                                                dir=work_dir)
                os.close(fd)
                out = Path(out_name)
                rc = run_pngquant(tmp, out, opt.quality, opt.dither)
                if rc == RC_PNGQUANT_OK and out.exists() and out.stat().st_size < tmp.stat().st_size:
                    os.replace(out, tmp)
                    result["lossy"] = True
                    result["stages"].append(f"pngquant({opt.quality})")
                    if oxipng is not None:
                        oxipng_optimize(tmp, opt.level)
                        result["stages"].append("oxipng收尾")
                elif rc == RC_PNGQUANT_LOW_QUALITY:
                    result["stages"].append("pngquant拒绝(低于质量下限)")
                elif rc == RC_PNGQUANT_OK:
                    result["stages"].append("pngquant无收益(保留无损)")
                else:
                    result["stages"].append(f"pngquant失败(rc={rc})")
                if out.exists():
                    out.unlink()

        # ③ 只有确实变小才替换
        new_size = tmp.stat().st_size
        gain = (original_size - new_size) * 100.0 / original_size if original_size else 0.0
        if new_size < original_size and gain >= opt.min_gain:
            if not opt.dry_run:
                if backup is not None:
                    backup.parent.mkdir(parents=True, exist_ok=True)
                    if not backup.exists():
                        shutil.copy2(filepath, backup)
                os.replace(tmp, filepath)
                tmp = None
            result["compressed"] = new_size
        else:
            result["compressed"] = original_size
            result["stages"].append("(skip:无收益)")

    except Exception as exc:  # noqa: BLE001 - 单文件失败不影响整批
        result["error"] = f"{type(exc).__name__}: {exc}"
        result["compressed"] = result["original"]
    finally:
        if tmp is not None and tmp.exists():
            try:
                tmp.unlink()
            except OSError:
                pass
    return result


# ---------------------------------------------------------------------------
# 校验
# ---------------------------------------------------------------------------
def psnr_over_opaque(orig: Path, new: Path) -> Tuple[int, float]:
    """
    返回 (alpha 差异像素数, 不透明区域 PSNR(dB))。
    无损模式下两者应为 (0, 99.0)。
    """
    from PIL import ImageChops, ImageStat

    a = Image.open(orig).convert("RGBA")
    b = Image.open(new).convert("RGBA")
    if a.size != b.size:
        return -1, 0.0
    alpha_diff = ImageChops.difference(a.getchannel("A"), b.getchannel("A"))
    bad_alpha = 0 if alpha_diff.getextrema() == (0, 0) else -1
    mask = a.getchannel("A").point(lambda v: 255 if v > 128 else 0)
    blank = Image.new("RGBA", a.size)
    ra = Image.composite(a, blank, mask).convert("RGB")
    rb = Image.composite(b, blank, mask).convert("RGB")
    stat = ImageStat.Stat(ImageChops.difference(ra, rb), mask)
    mse = sum(stat.mean[i] ** 2 for i in range(3)) / 3.0
    return bad_alpha, (99.0 if mse == 0 else 10 * math.log10(255.0 ** 2 / mse))


# ---------------------------------------------------------------------------
# 进度条
# ---------------------------------------------------------------------------
class Progress:
    """
    单行进度条：
      - 终端（TTY）下原地刷新，显示百分比、已用时间、预计剩余
      - 输出被重定向时按 10% 粒度打印，避免刷屏
    """

    def __init__(self, total: int, enabled: bool = True, stream=None):
        self.total = max(1, total)
        self.enabled = enabled
        self.stream = stream or sys.stdout
        self.tty = bool(getattr(self.stream, "isatty", lambda: False)())
        self.started = time.monotonic()
        self._last_bucket = -1

    def update(self, done: int) -> None:
        if not self.enabled:
            return
        elapsed = time.monotonic() - self.started
        ratio = done / self.total
        eta = elapsed * (self.total - done) / done if done else 0.0
        if self.tty:
            width = 28
            filled = int(width * ratio)
            bar = "#" * filled + "-" * (width - filled)
            self.stream.write(f"\r  [{bar}] {done}/{self.total} {ratio * 100:5.1f}%  "
                              f"已用 {elapsed:4.0f}s  剩余 {eta:4.0f}s ")
            self.stream.flush()
            return
        bucket = int(ratio * 10)
        if bucket != self._last_bucket or done == self.total:
            self._last_bucket = bucket
            self.stream.write(f"  进度 {done}/{self.total} ({ratio * 100:5.1f}%)  "
                              f"已用 {elapsed:.0f}s 剩余 {eta:.0f}s\n")
            self.stream.flush()

    def finish(self) -> None:
        if self.enabled and self.tty:
            self.stream.write("\n")
            self.stream.flush()


# ---------------------------------------------------------------------------
# 扫描
# ---------------------------------------------------------------------------
def scan_targets(targets: List[str]) -> List[Tuple[Path, Path, Optional[Path]]]:
    """
    展开目标，返回 [(文件, 归属根目录, 备份路径)]。
    目录递归扫描（按魔数判断，不依赖扩展名），文件直接纳入。
    """
    entries: List[Tuple[Path, Path, Optional[Path]]] = []
    for raw in targets:
        target = Path(raw).resolve()
        if target.is_dir():
            root = target
            for entry in sorted(root.rglob("*")):
                if not entry.is_file() or not is_png(entry):
                    continue
                rel = entry.relative_to(root)
                # 跳过上次残留的临时文件与备份目录，避免把自己当输入再压一遍
                if entry.name.startswith(TMP_PREFIX) or any(p.endswith("_backup") for p in rel.parts):
                    continue
                entries.append((entry, root, root.parent / (root.name + "_backup") / rel))
        elif target.is_file() and is_png(target) and not target.name.startswith(TMP_PREFIX):
            root = target.parent
            entries.append((target, root,
                            root.parent / (root.name + "_backup") / target.name))
        else:
            print(f"  跳过（非 PNG 文件或目录不存在）: {raw}")
    return entries


# ---------------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------------
def main() -> None:
    parser = argparse.ArgumentParser(
        description="PNG 批量压缩：默认无损（oxipng），--lossy 启用 pngquant 有损",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""示例:
  %(prog)s res                        # 无损压缩（默认）
  %(prog)s res --dry-run              # 只统计收益，不改文件
  %(prog)s res --lossy                # 无损基础上叠加 pngquant
  %(prog)s res --lossy --quality 80-95 --lossy-anim
  %(prog)s res --backup --verify      # 备份原图 + 压缩后校验
""",
    )
    parser.add_argument("targets", nargs="+", help="目录或 PNG 文件（可多个）")
    parser.add_argument("--lossy", action="store_true",
                        help="启用有损压缩（pngquant）；默认只做无损")
    parser.add_argument("--quality", default=DEFAULT_QUALITY,
                        help=f"pngquant 质量区间（默认 {DEFAULT_QUALITY}，仅 --lossy 生效）")
    parser.add_argument("--level", type=int, default=DEFAULT_LEVEL,
                        help=f"oxipng 优化级别 0-6（默认 {DEFAULT_LEVEL}）")
    parser.add_argument("--lossy-anim", action="store_true",
                        help="对帧序列目录做有损（已是默认行为，保留该参数以便显式声明）")
    parser.add_argument("--no-lossy-anim", action="store_true",
                        help="对帧序列目录跳过有损（避免逐帧量化造成动画闪烁）")
    parser.add_argument("--dither", action="store_true",
                        help="有损时保留 pngquant 抖动（默认关闭，减少帧间噪声）")
    parser.add_argument("--min-gain", type=float, default=0.0,
                        help="收益低于该百分比就不替换（默认 0）")
    parser.add_argument("--dry-run", action="store_true", help="只统计收益，不修改文件")
    parser.add_argument("--backup", action="store_true",
                        help="压缩前把原图备份到 <目标名>_backup/")
    parser.add_argument("--verify", action="store_true",
                        help="压缩后校验（无损：逐像素；有损：PSNR），需配合 --backup")
    parser.add_argument("--jobs", type=int, default=min(8, os.cpu_count() or 1),
                        help="并行线程数（默认 min(8, CPU 数)）")
    parser.add_argument("--quiet", action="store_true",
                        help="不逐文件打印，改为单行进度条 + 汇总")
    parser.add_argument("--no-progress", action="store_true",
                        help="不显示进度条（与 --quiet 搭配时完全静默）")
    args = parser.parse_args()

    args.pngquant = pngquant_available() and args.lossy
    if args.lossy and not args.pngquant:
        print("⚠ 未检测到 pngquant，--lossy 将退化为无损；安装: pip install pngquant-cli\n")
    if oxipng is None:
        print("⚠ 未检测到 pyoxipng，无损阶段退化为 Pillow 重编码（收益大幅下降）")
        print("  安装: pip install pyoxipng\n")
    if args.verify and not args.backup:
        sys.exit("错误: --verify 需要 --backup（否则没有原图可对比）")

    entries = scan_targets(args.targets)
    if not entries:
        sys.exit("未找到 PNG 文件")
    if not args.backup:
        # 未要求备份时清空备份路径，避免误建 <目标>_backup 目录
        entries = [(path, root, None) for path, root, _ in entries]

    total_before = sum(p.stat().st_size for p, _, _ in entries)

    # 备份目录预检：已存在就拒绝，避免覆盖上一次的原始图（按顶层 <目标>_backup 判）
    backup_roots = sorted({root.parent / (root.name + "_backup")
                           for _, root, _ in entries})
    if args.backup:
        for d in backup_roots:
            if d.exists():
                sys.exit(f"错误: 备份目录已存在，先移除再跑 —— {d}")

    mode_desc = "无损" if not args.lossy else f"无损+pngquant({args.quality})"
    print(f"🔍 扫描: {len(entries)} 张 PNG，{fmt_size(total_before)}，模式 {mode_desc}")
    if args.dry_run:
        print("  [预览模式] 不修改任何文件\n")

    seq_cache: Dict[str, bool] = {}
    results: List[dict] = []
    started = time.monotonic()
    total = len(entries)
    progress = Progress(total, enabled=args.quiet and not args.no_progress)

    with ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
        futures = {
            pool.submit(process_one, path, str(path.relative_to(root)), backup, args, seq_cache): path
            for path, root, backup in entries
        }
        for done, future in enumerate(as_completed(futures), 1):
            result = future.result()
            results.append(result)
            progress.update(done)
            if not args.quiet:
                if result["error"]:
                    status = "❌ 失败"
                elif result["skipped"]:
                    status = f"➖ {result['skipped']}"
                elif result["compressed"] < result["original"]:
                    saved = result["original"] - result["compressed"]
                    pct = saved * 100.0 / result["original"] if result["original"] else 0
                    status = f"✅ -{fmt_size(saved)} ({pct:.0f}%)"
                else:
                    status = "➖ 无变化"
                stages = " → ".join(result["stages"]) or "-"
                print(f"  [{done}/{total}] {Path(result['rel']).name}  {status}  |  {stages}")
                if result["error"]:
                    print(f"         {result['error']}")

    elapsed = time.monotonic() - started
    progress.finish()

    # ---- 汇总：失败按原始大小计入，避免"越失败越省"的假象 ----
    failed = [r for r in results if r["error"]]
    skipped = [r for r in results if r["skipped"]]
    changed = [r for r in results if not r["error"] and not r["skipped"] and r["compressed"] < r["original"]]
    same = [r for r in results if not r["error"] and not r["skipped"] and r["compressed"] >= r["original"]]
    total_after = sum(r["compressed"] for r in results)
    saved = total_before - total_after

    print(f"\n{'=' * 58}")
    print(f"  压缩{'预览' if args.dry_run else ''}完成（{mode_desc}）")
    print(f"{'=' * 58}")
    print(f"  文件总数:    {len(results)}")
    print(f"  成功压缩:    {len(changed)}")
    print(f"  跳过(无益):  {len(same)}")
    if skipped:
        print(f"  跳过(APNG):  {len(skipped)}")
    if failed:
        print(f"  失败:        {len(failed)}")
    print(f"  原始大小:    {fmt_size(total_before)}")
    print(f"  压缩后大小:  {fmt_size(total_after)}")
    if total_before:
        print(f"  节省空间:    {fmt_size(saved)} ({saved / total_before * 100:.1f}%)")
    print(f"  耗时:        {elapsed:.1f}s")

    if changed:
        print("\n  收益最大的 5 张:")
        for r in sorted(changed, key=lambda x: x["compressed"] - x["original"])[:5]:
            print(f"    {Path(r['rel']).name:<44} {fmt_size(r['original']):>9} → "
                  f"{fmt_size(r['compressed']):>9}  "
                  f"({(r['compressed'] - r['original']) * 100 / r['original']:+.1f}%)")

    # ---- 校验 ----
    if args.verify:
        print("\n校验中...")
        bad = 0
        worst: List[Tuple[float, str]] = []
        for result in results:
            if result["error"] or result["skipped"] or result["compressed"] >= result["original"]:
                continue
            backup = result["backup"]
            if backup is None or not backup.exists():
                continue
            alpha_bad, psnr = psnr_over_opaque(backup, result["path"])
            if args.lossy:
                worst.append((psnr, result["rel"]))
            else:
                if alpha_bad != 0 or psnr < 99.0:
                    print(f"  ✗ 像素不一致: {result['rel']}")
                    bad += 1
        if args.lossy:
            worst.sort()
            print(f"  PSNR(不透明区): 最差 {worst[0][0]:.1f} dB ({worst[0][1][:40]})，"
                  f"中位 {worst[len(worst) // 2][0]:.1f} dB" if worst else "  无可校验文件")
            if worst and worst[0][0] < 35:
                print("  ⚠ 有文件 PSNR < 35 dB，建议提高 --quality 或改用无损模式")
        else:
            print(f"  {len(changed)} 张比对完成，像素不一致 {bad} 张  " +
                  ("✓ 无损验证通过" if bad == 0 else "✗ 有文件被改动!"))

    if args.backup and not args.dry_run:
        print(f"\n  备份: {', '.join(str(d) for d in backup_roots)}")

    # ---- 模式提示 ----
    prog = Path(sys.argv[0]).name
    if not args.lossy:
        print("\n💡 当前是无损模式（像素完全不变）。如果压缩率不够，可加 --lossy 叠加有损压缩：")
        print(f"   {prog} {' '.join(args.targets)} --lossy")
    else:
        print("\n⚠ 当前已启用有损压缩：--quality 只是 pngquant 的质量下限。"
              "已经是调色板图的文件会自动跳过 pngquant，重复执行通常不会继续劣化；"
              "未被量化的图仍会再次尝试量化。")
        anim_lossy = sum(1 for r in results if r.get("anim") and r.get("lossy"))
        if args.lossy_anim:
            print("⚠ 已启用 --lossy-anim：帧序列目录同样走 pngquant，"
                  "逐帧量化可能让动画出现闪烁，建议抽帧对比后再上线。")
        elif anim_lossy:
            print(f"⚠ 其中 {anim_lossy} 张属于帧序列目录，已按默认策略做有损；"
                  "若发现动画闪烁，可加 --no-lossy-anim 让帧序列保持无损。")

    # ---- 退出码：有失败即非 0，方便接到构建脚本里 ----
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
