/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/slider/slider_view.cc
 * @Description: 数字华容道棋盘控件（4x4 滑块拼图）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "slider_view.h"
#include "egg_style.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>
#include <string>

DECLARE_WIDGET(SliderView);

namespace {

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

    const int kDirs[4][2] = { { 0, -1 }, { 0, 1 }, { -1, 0 }, { 1, 0 } };

} // namespace

SliderView::SliderView(int w, int h) : View(w, h) {
    reset();
}

SliderView::SliderView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

SliderView::~SliderView() { }

void SliderView::notifyState() {
    if (mOnStateChange) mOnStateChange(mMoves, mSolved ? 1 : 0);
}

void SliderView::swapWithBlank(int index) {
    if (index < 0 || index >= SIZE * SIZE) return;
    std::swap(mTiles[index], mTiles[mBlank]);
    mBlank = index;
}

void SliderView::reset() {
    for (int i = 0; i < SIZE * SIZE - 1; ++i) mTiles[i] = i + 1;
    mTiles[SIZE * SIZE - 1] = 0;
    mBlank = SIZE * SIZE - 1;
    mMoves = 0;
    mSolved = false;
    mTracking = false;

    // 从复原状态随机走步打乱，保证一定有解
    int last = -1;
    for (int step = 0; step < 240; ++step) {
        const int br = mBlank / SIZE;
        const int bc = mBlank % SIZE;
        int choices[4];
        int count = 0;
        for (int d = 0; d < 4; ++d) {
            const int r = br + kDirs[d][0];
            const int c = bc + kDirs[d][1];
            if (r < 0 || r >= SIZE || c < 0 || c >= SIZE) continue;
            const int idx = r * SIZE + c;
            if (idx == last) continue;
            choices[count++] = idx;
        }
        if (count == 0) continue;
        std::uniform_int_distribution<int> dist(0, count - 1);
        const int next = choices[dist(randomEngine())];
        last = mBlank;
        swapWithBlank(next);
    }

    bool solved = true;
    for (int i = 0; i < SIZE * SIZE - 1; ++i)
        if (mTiles[i] != i + 1) { solved = false; break; }
    if (solved) {
        const int bc = mBlank % SIZE;
        swapWithBlank(bc + 1 < SIZE ? mBlank + 1 : mBlank - 1);
    }
    notifyState();
    invalidate();
}

bool SliderView::moveDirection(int dx, int dy) {
    if (mSolved) return false;
    const int br = mBlank / SIZE;
    const int bc = mBlank % SIZE;
    // 方块移动方向 (dx,dy)，其来源格为空格的反方向
    const int sr = br - dy;
    const int sc = bc - dx;
    if (sr < 0 || sr >= SIZE || sc < 0 || sc >= SIZE) return false;
    return moveTile(sr * SIZE + sc);
}

bool SliderView::moveTile(int index) {
    if (mSolved || index < 0 || index >= SIZE * SIZE) return false;
    if (mTiles[index] == 0) return false;
    const int br = mBlank / SIZE;
    const int bc = mBlank % SIZE;
    const int r = index / SIZE;
    const int c = index % SIZE;
    if (std::abs(r - br) + std::abs(c - bc) != 1) return false;

    swapWithBlank(index);
    ++mMoves;
    bool solved = true;
    for (int i = 0; i < SIZE * SIZE - 1; ++i)
        if (mTiles[i] != i + 1) { solved = false; break; }
    mSolved = solved;
    notifyState();
    invalidate();
    return true;
}

int SliderView::cellAt(float x, float y) const {
    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return -1;
    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.035;
    const double cell = (side - margin * 2.0) / SIZE;
    const double x0 = x - (left + margin);
    const double y0 = y - (top + margin);
    if (x0 < 0 || y0 < 0 || x0 >= cell * SIZE || y0 >= cell * SIZE) return -1;
    return static_cast<int>(y0 / cell) * SIZE + static_cast<int>(x0 / cell);
}

bool SliderView::onTouchEvent(cdroid::MotionEvent& evt) {
    switch (evt.getAction()) {
    case cdroid::MotionEvent::ACTION_DOWN:
        mDownX = evt.getX();
        mDownY = evt.getY();
        mTracking = true;
        return true;
    case cdroid::MotionEvent::ACTION_UP: {
        if (!mTracking) return true;
        mTracking = false;
        if (mSolved) {
            reset();
            return true;
        }
        const float dx = evt.getX() - mDownX;
        const float dy = evt.getY() - mDownY;
        const float threshold = std::max(20.f, std::min(getWidth(), getHeight()) * 0.05f);
        if (std::fabs(dx) > threshold || std::fabs(dy) > threshold) {
            if (std::fabs(dx) > std::fabs(dy)) moveDirection(dx > 0 ? 1 : -1, 0);
            else moveDirection(0, dy > 0 ? 1 : -1);
        } else {
            const int cell = cellAt(evt.getX(), evt.getY());
            if (cell >= 0) moveTile(cell);
        }
        return true;
    }
    case cdroid::MotionEvent::ACTION_CANCEL:
        mTracking = false;
        return true;
    default:
        return true;
    }
}

void SliderView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return;
    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.035;
    const double cell = (side - margin * 2.0) / SIZE;
    const double gx = left + margin;
    const double gy = top + margin;

    static const uint32_t kColors[8] = {
        ARGB_CYAN, ARGB_PINK, ARGB_YELLOW, ARGB_GREEN,
        ARGB_ORANGE, ARGB_PURPLE, ARGB_BLUE, ARGB_TEXT_MUTED,
    };

    drawBoardBackground(canvas, left, top, side, side);

    for (int i = 0; i < SIZE * SIZE; ++i) {
        const int r = i / SIZE;
        const int c = i % SIZE;
        const double x = gx + c * cell + cell * 0.05;
        const double y = gy + r * cell + cell * 0.05;
        const double size = cell * 0.90;
        drawRoundRect(canvas, x, y, size, size, cell * 0.10);

        const int value = mTiles[i];
        if (value == 0) {
            canvas.set_color(ARGB_BG_TOP);
            canvas.fill_preserve();
            canvas.set_color(ARGB_BORDER);
            canvas.set_line_width(std::max(1.0, side * 0.002));
            canvas.stroke();
            continue;
        }
        canvas.set_color(kColors[(value - 1) % 8]);
        canvas.fill();
        drawText(canvas, std::to_string(value),
            static_cast<int>(x), static_cast<int>(y),
            static_cast<int>(size), static_cast<int>(size),
            static_cast<int>(cell * 0.42), ARGB_BUTTON_TEXT, "@font/bold", Gravity::CENTER);
    }

    if (mSolved) {
        drawOverlay(canvas, left, top, side, side, "SOLVED", "点击 / 回车 重新开始");
    }
}
