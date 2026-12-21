/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/snake/snake_view.cc
 * @Description: 贪吃蛇棋盘控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "snake_view.h"
#include "egg_style.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>
#include <vector>

DECLARE_WIDGET(SnakeView);

namespace {

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

} // namespace

SnakeView::SnakeView(int w, int h) : View(w, h) {
    reset();
}

SnakeView::SnakeView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

SnakeView::~SnakeView() { }

void SnakeView::reset() {
    mSnake.clear();
    mDir = mNextDir = DIR_RIGHT;
    const int cy = GRID / 2;
    mSnake.push_back(std::make_pair(GRID / 2 + 1, cy));
    mSnake.push_back(std::make_pair(GRID / 2, cy));
    mSnake.push_back(std::make_pair(GRID / 2 - 1, cy));
    mScore = 0;
    mGameOver = false;
    mTracking = false;
    spawnFood();
    if (mOnScoreChange) mOnScoreChange(mScore);
    invalidate();
}

bool SnakeView::occupied(int x, int y) const {
    for (const auto& p : mSnake) {
        if (p.first == x && p.second == y) return true;
    }
    return false;
}

void SnakeView::spawnFood() {
    std::vector<std::pair<int, int>> empty;
    for (int y = 0; y < GRID; ++y) {
        for (int x = 0; x < GRID; ++x) {
            if (!occupied(x, y)) empty.push_back(std::make_pair(x, y));
        }
    }
    if (empty.empty()) {
        mGameOver = true;
        return;
    }
    std::uniform_int_distribution<size_t> dist(0, empty.size() - 1);
    mFood = empty[dist(randomEngine())];
}

void SnakeView::turn(int direction) {
    if (mGameOver || direction < DIR_UP || direction > DIR_RIGHT) return;
    if (direction == mDir) return;
    if ((mDir == DIR_UP && direction == DIR_DOWN)
        || (mDir == DIR_DOWN && direction == DIR_UP)
        || (mDir == DIR_LEFT && direction == DIR_RIGHT)
        || (mDir == DIR_RIGHT && direction == DIR_LEFT)) return;
    mNextDir = direction;
}

void SnakeView::step() {
    if (mGameOver) return;

    mDir = mNextDir;
    int headX = mSnake.front().first;
    int headY = mSnake.front().second;
    switch (mDir) {
    case DIR_UP:    --headY; break;
    case DIR_DOWN:  ++headY; break;
    case DIR_LEFT:  --headX; break;
    case DIR_RIGHT: ++headX; break;
    default: break;
    }

    if (headX < 0 || headX >= GRID || headY < 0 || headY >= GRID) {
        mGameOver = true;
        invalidate();
        return;
    }

    const bool eating = (headX == mFood.first && headY == mFood.second);
    for (size_t i = 0; i < mSnake.size(); ++i) {
        if (!eating && i + 1 == mSnake.size()) continue;
        if (mSnake[i].first == headX && mSnake[i].second == headY) {
            mGameOver = true;
            invalidate();
            return;
        }
    }

    mSnake.push_front(std::make_pair(headX, headY));
    if (eating) {
        mScore += 10;
        spawnFood();
        if (mOnScoreChange) mOnScoreChange(mScore);
    } else {
        mSnake.pop_back();
    }
    invalidate();
}

bool SnakeView::onTouchEvent(cdroid::MotionEvent& evt) {
    switch (evt.getAction()) {
    case cdroid::MotionEvent::ACTION_DOWN:
        mDownX = evt.getX();
        mDownY = evt.getY();
        mTracking = true;
        return true;
    case cdroid::MotionEvent::ACTION_UP: {
        if (!mTracking) return true;
        mTracking = false;
        const float dx = evt.getX() - mDownX;
        const float dy = evt.getY() - mDownY;
        const float threshold = std::max(20.f, std::min(getWidth(), getHeight()) / 12.f);
        if (std::fabs(dx) < threshold && std::fabs(dy) < threshold) {
            if (mGameOver) reset();
            return true;
        }
        if (mGameOver) return true;
        if (std::fabs(dx) > std::fabs(dy)) turn(dx > 0 ? DIR_RIGHT : DIR_LEFT);
        else turn(dy > 0 ? DIR_DOWN : DIR_UP);
        return true;
    }
    case cdroid::MotionEvent::ACTION_CANCEL:
        mTracking = false;
        return true;
    default:
        return true;
    }
}

void SnakeView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return;

    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    drawBoardBackground(canvas, left, top, side, side);

    const double margin = side * 0.03;
    const double cell = (side - margin * 2.0) / GRID;
    const double gridX = left + margin;
    const double gridY = top + margin;

    canvas.set_color(ARGB_GRID_LINE);
    canvas.set_line_width(1);
    canvas.begin_new_path();
    for (int i = 0; i <= GRID; ++i) {
        const double gx = gridX + i * cell;
        const double gy = gridY + i * cell;
        canvas.move_to(gx, gridY);
        canvas.line_to(gx, gridY + GRID * cell);
        canvas.move_to(gridX, gy);
        canvas.line_to(gridX + GRID * cell, gy);
    }
    canvas.stroke();

    auto drawCell = [&](int x, int y, uint32_t color, double inset) {
        const double cx = gridX + x * cell + inset;
        const double cy = gridY + y * cell + inset;
        const double size = cell - inset * 2.0;
        drawRoundRect(canvas, cx, cy, size, size, cell * 0.2);
        canvas.set_color(color);
        canvas.fill();
    };

    drawCell(mFood.first, mFood.second, ARGB_PINK, cell * 0.16);

    int index = 0;
    for (const auto& p : mSnake) {
        drawCell(p.first, p.second, index == 0 ? ARGB_CYAN : ARGB_GREEN, cell * 0.10);
        ++index;
    }

    if (mGameOver) {
        drawOverlay(canvas, left, top, side, side, "GAME OVER", "点击棋盘 / 回车 重新开始");
    }
}
