/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/whack/whack_view.cc
 * @Description: 打地鼠棋盘控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "whack_view.h"
#include "egg_style.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <random>
#include <vector>

DECLARE_WIDGET(WhackView);

namespace {

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

} // namespace

WhackView::WhackView(int w, int h) : View(w, h) {
    reset();
}

WhackView::WhackView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

WhackView::~WhackView() { }

void WhackView::reset() {
    memset(mMoles, 0, sizeof(mMoles));
    mCursor = 4;
    mScore = 0;
    mTicksLeft = 60;
    mTimeLeft = 30;
    mGameOver = false;
    notifyState();
    invalidate();
}

void WhackView::notifyState() {
    if (mOnStateChange) mOnStateChange(mScore, mTimeLeft);
}

void WhackView::step() {
    if (mGameOver) return;

    if (mTicksLeft > 0) --mTicksLeft;
    mTimeLeft = (mTicksLeft + 1) / 2;

    for (int i = 0; i < SIZE * SIZE; ++i) {
        if (mMoles[i] > 0) --mMoles[i];
    }

    // 随机冒头（每次最多两处）
    for (int attempt = 0; attempt < 2; ++attempt) {
        if ((randomEngine()() % 100) >= 55) continue;
        std::vector<int> freeHoles;
        for (int i = 0; i < SIZE * SIZE; ++i)
            if (mMoles[i] <= 0) freeHoles.push_back(i);
        if (freeHoles.empty()) continue;
        std::uniform_int_distribution<size_t> dist(0, freeHoles.size() - 1);
        mMoles[freeHoles[dist(randomEngine())]] = 2;    // 持续 2 跳（约 1 秒）
    }

    if (mTicksLeft <= 0) {
        mTimeLeft = 0;
        mGameOver = true;
    }
    notifyState();
    invalidate();
}

void WhackView::moveCursor(int dx, int dy) {
    if (mGameOver) return;
    int row = mCursor / SIZE;
    int col = mCursor % SIZE;
    row = std::max(0, std::min(SIZE - 1, row + dy));
    col = std::max(0, std::min(SIZE - 1, col + dx));
    mCursor = row * SIZE + col;
    invalidate();
}

void WhackView::hit() {
    if (mGameOver) return;
    if (mMoles[mCursor] > 0) {
        mMoles[mCursor] = 0;
        mScore += 10;
        notifyState();
        invalidate();
    }
}

bool WhackView::onTouchEvent(cdroid::MotionEvent& evt) {
    if (evt.getAction() != cdroid::MotionEvent::ACTION_UP) return true;
    if (mGameOver) {
        reset();
        return true;
    }

    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.08;
    const double cell = (side - margin * 2.0) / SIZE;
    const double gx = left + margin;
    const double gy = top + margin;

    const int col = static_cast<int>((evt.getX() - gx) / cell);
    const int row = static_cast<int>((evt.getY() - gy) / cell);
    if (col < 0 || col >= SIZE || row < 0 || row >= SIZE) return true;

    mCursor = row * SIZE + col;
    hit();
    invalidate();
    return true;
}

void WhackView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return;

    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    drawBoardBackground(canvas, left, top, side, side);

    const double margin = side * 0.08;
    const double cell = (side - margin * 2.0) / SIZE;
    const double gx = left + margin;
    const double gy = top + margin;

    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            const int index = r * SIZE + c;
            const double x = gx + c * cell;
            const double y = gy + r * cell;
            const double pad = side * 0.016;

            // 地洞
            drawRoundRect(canvas, x + pad, y + pad, cell - pad * 2.0, cell - pad * 2.0, cell * 0.12);
            canvas.set_color(ARGB_CELL);
            canvas.fill_preserve();
            canvas.set_color(ARGB_BORDER);
            canvas.set_line_width(px(2));
            canvas.stroke();

            if (mMoles[index] > 0) {
                // 冒头地鼠：圆角方块 + 两只眼睛
                const double size = cell * 0.52;
                const double mx = x + (cell - size) / 2.0;
                const double my = y + (cell - size) / 2.0;
                drawRoundRect(canvas, mx, my, size, size, size * 0.28);
                canvas.set_color(ARGB_YELLOW);
                canvas.fill();

                const double eyeR = size * 0.085;
                canvas.set_color(ARGB_BUTTON_TEXT);
                canvas.begin_new_path();
                canvas.arc(mx + size * 0.32, my + size * 0.40, eyeR, 0, 2.0 * M_PI);
                canvas.fill();
                canvas.begin_new_path();
                canvas.arc(mx + size * 0.68, my + size * 0.40, eyeR, 0, 2.0 * M_PI);
                canvas.fill();
            }

            if (!mGameOver && index == mCursor) {
                drawRoundRect(canvas, x + pad, y + pad, cell - pad * 2.0, cell - pad * 2.0, cell * 0.12);
                canvas.set_color(ARGB_CYAN);
                canvas.set_line_width(px(3));
                canvas.stroke();
            }
        }
    }

    if (mGameOver) {
        drawOverlay(canvas, left, top, side, side, "TIME UP", "按回车 / 点击棋盘 重新开始");
    }
}
