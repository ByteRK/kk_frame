# egg — 彩蛋游戏机库

- 纯 C++ 静态库，界面由代码构建，**不包含 assets，也不生成独立 pak**，不会额外加载资源包。
- 不引用主工程的 `PageBase` / `wind_mgr` / `PAGE_EGG` / `R.h`，只依赖 Cdroid 控件接口。
- 复古游戏机风格：深色渐变背景、霓虹配色、CRT 扫描线、机台按键提示；全部样式集中在 `src/egg_style.h/.cc`。

## 目录结构

```text
library/egg/
├── CMakeLists.txt
├── README.md
├── include/              # 对外公共头文件
│   ├── egg_game.h        # 小游戏基类 EggGame + 注册信息 EggGameInfo
│   ├── egg_game_box.h    # 容器组件 EggGameBox
│   └── egg_key.h         # 公共按键映射（方向键 / WASD）
├── src/                  # 容器与公共基础设施
│   ├── egg_game_box.cc
│   ├── egg_game.cc
│   ├── egg_game_grid.h/.cc # 分类卡片网格选择页（分类标签 + 4x2 分页）
│   └── egg_style.h/.cc     # 统一主题样式与绘制辅助
└── game/                 # 所有小游戏，每款一个独立文件夹
    ├── 2048/             # egg_2048_game.* + game_2048_view.*
    ├── snake/            # egg_snake_game.* + snake_view.*
    ├── breakout/         # egg_breakout_game.* + breakout_view.*
    ├── tetris/           # egg_tetris_game.* + tetris_view.*
    ├── flappy/           # egg_flappy_game.* + flappy_view.*
    ├── tictactoe/        # egg_tictactoe_game.* + tictactoe_view.*
    ├── gomoku/           # egg_gomoku_game.* + gomoku_view.*
    ├── whack/            # egg_whack_game.* + whack_view.*
    ├── minesweeper/      # egg_minesweeper_game.* + minesweeper_view.*
    ├── memory/           # egg_memory_game.* + memory_view.*
    ├── connect4/         # egg_connect4_game.* + connect4_view.*
    ├── reversi/          # egg_reversi_game.* + reversi_view.*
    ├── slider/           # egg_slider_game.* + slider_view.*
    ├── match3/           # egg_match3_game.* + match3_view.*
    ├── link/             # egg_link_game.* + link_view.*
    ├── spaceshooter/     # egg_spaceshooter_game.* + spaceshooter_view.*
    ├── frogger/          # egg_frogger_game.* + frogger_view.*
    ├── pacman/           # egg_pacman_game.* + pacman_view.*
    ├── racer/            # egg_racer_game.* + racer_view.*
    ├── stack/            # egg_stack_game.* + stack_view.*
    ├── pianotiles/       # egg_pianotiles_game.* + pianotiles_view.*
    └── dino/             # egg_dino_game.* + dino_view.*
```

## 公共组件

- [`include/egg_game_box.h`](include/egg_game_box.h)：游戏机容器组件 `EggGameBox`
  - 进入后显示**分类卡片网格选择页**（`src/egg_game_grid.h/.cc`）：
    - 卡片数据全部来自注册表（游戏名 / 分类 / 图标 / 简介 / 操作提示 / 强调色），选择页不硬编码游戏信息；
    - 顶部分类标签由注册表自动生成：`全部` + 当前游戏分类（棋牌 / 益智 / 街机），标签自动统计数量；
    - 每页 4 列 × 2 行共 8 张卡片（当前 22 款游戏共 3 页），右上角显示页码与 `<` `>` 翻页按钮，选中卡片高亮；
    - 键盘：方向键 / WASD 在网格中移动（自动跨页），Enter / Space / DPAD_CENTER 启动，`M` 循环切换分类；
    - 触摸：点击分类标签筛选，点击翻页按钮翻页，点击卡片直接进入游戏，点击标题行右侧「退出」按钮退出（触发 `OnExit`）；
    - Esc / BACK 退出（触发 `OnExit`）；
  - 游戏内：方向键 / WASD 及各类按键转发给当前游戏；触摸操作由各游戏棋盘直接响应（点击 / 滑动 / 拖动），左上角「返回菜单」按钮或 Esc / BACK 回到选择页；
  - `setOnExit()` 设置退出回调，`handleKey()` 转发页面按键，`showGameList()` 回到选择页，`restartCurrentGame()` 重开当前游戏。
- [`include/egg_game.h`](include/egg_game.h)：小游戏基类 `EggGame`（游戏根视图，内置 `startTick()/stopTick()/onTick()` 周期定时器）与注册信息 `EggGameInfo`；`EggGameInfo::category` 配置游戏在首页的分类。
- [`include/egg_key.h`](include/egg_key.h)：公共按键映射 `egg::keyFromCode()` / `egg::keyFromEvent()`，方向键与 WASD 自动等价；另提供 `Mode`（M 切换模式）与 `Flag`（F 插旗）。
- 内置小游戏（共 22 款，均位于 `game/` 下各自目录）：`2048`、`贪吃蛇`、`打砖块`、`俄罗斯方块`、`像素小鸟`、`井字棋`、`五子棋`、`打地鼠`、`扫雷`、`记忆翻牌`、`四子棋`、`翻转棋`、`数字华容道`、`三消`、`连连看`、`打飞机`、`青蛙过河`、`吃豆人`、`赛车躲避`、`叠方块`、`别踩白块`、`恐龙快跑`。
  - 井字棋 / 五子棋 / 四子棋 / 翻转棋支持人机（vs AI）与双人对战，按 `M` 或点击「模式」按钮切换；触摸采用「先点选预览（半透明棋子 + 高亮），再点同一位置确认」的方式，避免误触放错，键盘回车仍直接落子；
  - 像素小鸟点击 / 空格拍翅；扫雷点击翻开、长按插旗（键盘 `F` 插旗），首次翻开保证安全；
  - 数字华容道支持方向键 / 点击 / 滑动，四子棋与翻转棋带电脑对手；三消支持点击或滑动交换相邻宝石；连连看点击两个相同图案且连线不超过两次转弯即可消除（无解时自动重排）；
  - 俄罗斯方块支持触摸：面板提供「← 旋转 → ↓」按钮（按住可连续移动 / 下落），也可在棋盘上轻点旋转、左右滑动移动、上滑旋转、下滑软降；游戏结束点击棋盘重开；
  - 打飞机支持触摸：单指按住自动连续射击并拖动移动飞船（键盘方向键 + 空格仍可用）；
  - 其余动作类游戏（打砖块 / 青蛙过河 / 吃豆人 / 赛车躲避 / 叠方块 / 别踩白块 / 恐龙快跑等）均同时支持触摸与按键操作，卡片提示与面板说明均以触摸方式为主进行展示；
- 样式与通用面板：`src/egg_style.h/.cc`（调色板、尺寸、背景/按钮/卡片、`createGamePanel()`、`createGameRoot()`、`drawText()`、扫描线、游戏结束遮罩等）。
  - `createGameRoot(board, panel, width, height)` 可为不同游戏指定不同游戏区尺寸（dp，默认 420x420）：俄罗斯方块 240x420、像素小鸟 520x400、井字棋 336x336、五子棋 440x440、打飞机 520x400、赛车躲避 320x420、叠方块 260x420、别踩白块 320x420、恐龙快跑 520x400，其余为 420x420；
  - `GamePanel` 提供 `scoreLabel` / `extraLabel`，便于按模式切换统计标签。

## 接入方式

主工程实现 `PAGE_EGG` 页面（见 `src/app/page/view/page_egg.cc`）：

```cpp
EggGameBox* box = new EggGameBox(0, 0);
box->setOnExit([]() { g_windMgr->goToPageBack(); });
mRootView->addView(box, new RelativeLayout::LayoutParams(MATCH_PARENT, MATCH_PARENT));
```

页面按键通过 `box->handleKey(evt)` 转发；每次进入页面调用 `box->showGameList()`。

## 新增小游戏

1. 在 `library/egg/game/<game>/` 下新建文件：一个继承 `EggGame` 的小游戏类（构建界面、实现 `onKeyEvent()` 与 `static EggGameInfo info()`），以及实现该游戏的棋盘/控件；
2. 在 `info()` 中设置 `info.category`（如 `棋牌` / `益智` / `街机`），首页会自动生成对应分类标签与数量；未设置分类的游戏只出现在 `全部` 中；
3. 使用 `egg::keyFromEvent()` 获取方向/确认键，保持方向键与 WASD 同时生效；需要时可用 `egg::Key::Mode`（M）与 `egg::Key::Flag`（F）；同时在棋盘控件中实现 `onTouchEvent()` 支持触屏操作，并让 `info.hint` 与面板说明优先描述触摸方式；
4. 在 `createGameRoot(board, panel, width, height)` 中为本游戏指定合适的游戏区尺寸；
5. 在 `src/egg_game_box.cc` 的 `registerBuiltinGames()` 中引用并登记一行：

```cpp
#include "game/xxx/egg_xxx_game.h"
...
EggGameBox::registerGame(XxxGame::info(), []() -> EggGame* { return new XxxGame(); });
```

`order` 越小排序越靠前，容器会自动生成对应的选择卡片并接入分类卡片网格。

## 样式集中管理

所有页面/小游戏只引用 `src/egg_style.h` 中的调色板常量与控件/绘制辅助函数，不在各文件分散定义颜色与尺寸。
