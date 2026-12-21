/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/pianotiles/pianotiles_view.cc
 * @Description: 别踩白块游戏控件（四列下落的方块，落到判定线时点击）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "pianotiles_view.h"
#include "egg_style.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>

DECLARE_WIDGET(PianoTilesView);

namespace {

    const float WORLD_W = 320.f;
    const float WORLD_H = 420.f;
    const float COL_W = WORLD_W / PianoTilesView::COLS;
    const float ROW_H = 70.f;
    const float HIT_LINE = WORLD_H - ROW_H;

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

} // namespace

PianoTilesView::PianoTilesView(int w, int h) : View(w, h) {
    reset();
}

PianoTilesView::PianoTilesView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

PianoTilesView::~PianoTilesView() { }

void PianoTilesView::notifyState() {
    if (mOnStateChange) mOnStateChange(mScore, mGameOver ? 1 : 0);
}

int PianoTilesView::nextColumn() const {
    int col = static_cast<int>(randomEngine()() % COLS);
    const size_t n = mTiles.size();
    if (n >= 2 && mTiles[n - 1].col == col && mTiles[n - 2].col == col) {
        col = (col + 1 + static_cast<int>(randomEngine()() % (COLS - 1))) % COLS;
    }
    return col;
}

void PianoTilesView::reset() {
    mTiles.clear();
    const float bottomY = WORLD_H - ROW_H - 120.f;
    for (int i = 0; i < 8; ++i) {
        Tile t;
        t.y = bottomY - i * ROW_H;
        t.col = nextColumn();
        mTiles.push_back(t);
    }
    mCursor = 0;
    mScore = 0;
    mGameOver = false;
    notifyState();
    invalidate();
}

void PianoTilesView::moveCursor(int dx) {
    if (mGameOver) return;
    mCursor = std::max(0, std::min(static_cast<int>(COLS) - 1, mCursor + dx));
    invalidate();
}

void PianoTilesView::hitColumn(int col) {
    if (mGameOver || mTiles.empty()) return;
    if (col < 0 || col >= COLS) return;
    Tile& bottom = mTiles.front();
    if (bottom.col != col) return;                       // 点错列忽略
    if (bottom.y < HIT_LINE) return;                     // 还没到判定区
    if (bottom.y >= WORLD_H) return;                     // 已落地，等待下一帧判定失败

    mTiles.erase(mTiles.begin());
    ++mScore;
    if (mTiles.empty()) {
        Tile t;
        t.y = -ROW_H;
        t.col = nextColumn();
        mTiles.push_back(t);
    }
    notifyState();
    invalidate();
}

void PianoTilesView::confirm() {
    hitColumn(mCursor);
}

void PianoTilesView::step(int deltaMs) {
    if (mGameOver) return;
    const float dt = std::min(0.05f, std::max(0, deltaMs) / 1000.f);
    if (dt <= 0.f) return;
    const float speed = 130.f + std::min(180.f, mScore * 3.f);
    for (auto& t : mTiles) t.y += speed * dt;

    if (!mTiles.empty() && mTiles.front().y >= WORLD_H) {
        mGameOver = true;
        notifyState();
        invalidate();
        return;
    }
    while (!mTiles.empty() && mTiles.back().y >= 0.f) {
        Tile t;
        t.y = mTiles.back().y - ROW_H;
        t.col = nextColumn();
        mTiles.push_back(t);
    }
    invalidate();
}

bool PianoTilesView::onTouchEvent(cdroid::MotionEvent& evt) {
    if (evt.getAction() != cdroid::MotionEvent::ACTION_DOWN) return true;
    if (mGameOver) {
        reset();
        return true;
    }
    const int width = getWidth();
    const int height = getHeight();
    const double scale = std::min(width / static_cast<double>(WORLD_W),
        height / static_cast<double>(WORLD_H));
    if (scale <= 0.0) return true;
    const double offX = (width - WORLD_W * scale) / 2.0;
    const float wx = static_cast<float>((evt.getX() - offX) / scale);
    if (wx < 0.f || wx >= WORLD_W) return true;
    const int col = std::max(0, std::min(static_cast<int>(COLS) - 1,
        static_cast<int>(wx / COL_W)));
    mCursor = col;
    hitColumn(col);
    return true;
}

void PianoTilesView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const int width = getWidth();
    const int height = getHeight();
    const double scale = std::min(width / static_cast<double>(WORLD_W),
        height / static_cast<double>(WORLD_H));
    if (scale <= 0.0) return;
    const double offX = (width - WORLD_W * scale) / 2.0;
    const double offY = (height - WORLD_H * scale) / 2.0;

    static const uint32_t kColColors[COLS] = {
        ARGB_CYAN, ARGB_PINK, ARGB_YELLOW, ARGB_GREEN,
    };

    canvas.save();
    canvas.translate(offX, offY);
    canvas.scale(scale, scale);

    canvas.rectangle(0, 0, static_cast<int>(WORLD_W), static_cast<int>(WORLD_H));
    canvas.set_color(ARGB_BG_TOP);
    canvas.fill();

    canvas.set_color(ARGB_GRID_LINE);
    canvas.set_line_width(1.5);
    for (int i = 1; i < COLS; ++i) {
        canvas.begin_new_path();
        canvas.move_to(i * COL_W, 0);
        canvas.line_to(i * COL_W, WORLD_H);
        canvas.stroke();
    }

    for (const auto& t : mTiles) {
        if (t.y + ROW_H < 0.f || t.y > WORLD_H) continue;
        const double x = t.col * COL_W + 2.0;
        drawRoundRect(canvas, x, t.y, COL_W - 4.0, ROW_H - 3.0, 7.0);
        canvas.set_color(kColColors[t.col % COLS]);
        canvas.fill_preserve();
        canvas.set_color(ARGB_BUTTON_TEXT);
        canvas.set_line_width(2.0);
        canvas.stroke();
    }

    // 判定线
    canvas.set_color(ARGB_YELLOW);
    canvas.set_line_width(3.0);
    canvas.begin_new_path();
    canvas.move_to(0, HIT_LINE);
    canvas.line_to(WORLD_W, HIT_LINE);
    canvas.stroke();

    // 键盘光标
    if (!mGameOver) {
        drawRoundRect(canvas, mCursor * COL_W + 4.0, HIT_LINE + 4.0,
            COL_W - 8.0, ROW_H - 8.0, 7.0);
        canvas.set_color(ARGB_YELLOW);
        canvas.set_line_width(3.0);
        canvas.stroke();
    }

    if (mGameOver) {
        drawOverlay(canvas, 0, 0, WORLD_W, WORLD_H, "GAME OVER", "点击 / 回车 重新开始");
    }

    canvas.restore();
}
