/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/memory/memory_view.cc
 * @Description: 记忆翻牌棋盘控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "memory_view.h"
#include "egg_style.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <random>
#include <string>

DECLARE_WIDGET(MemoryView);

namespace {

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

    const uint32_t kPairColors[8] = {
        egg::style::ARGB_CYAN, egg::style::ARGB_PINK, egg::style::ARGB_YELLOW,
        egg::style::ARGB_GREEN, egg::style::ARGB_ORANGE, egg::style::ARGB_PURPLE,
        egg::style::ARGB_BLUE, egg::style::ARGB_TEXT_MUTED,
    };

} // namespace

MemoryView::MemoryView(int w, int h) : View(w, h) {
    reset();
}

MemoryView::MemoryView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

MemoryView::~MemoryView() { }

void MemoryView::reset() {
    for (int i = 0; i < 8; ++i) {
        mCards[i * 2] = i + 1;
        mCards[i * 2 + 1] = i + 1;
    }
    std::shuffle(mCards, mCards + COLS * ROWS, randomEngine());
    memset(mRevealed, 0, sizeof(mRevealed));
    memset(mMatched, 0, sizeof(mMatched));
    mCursor = 0;
    mFirst = mSecond = -1;
    mMismatchMs = 0;
    mMoves = 0;
    mMatchedPairs = 0;
    mGameOver = false;
    notifyState();
    invalidate();
}

void MemoryView::notifyState() {
    if (mOnStateChange) mOnStateChange(mMoves, mMatchedPairs);
}

void MemoryView::moveCursor(int dx, int dy) {
    if (mGameOver) return;
    int row = mCursor / COLS;
    int col = mCursor % COLS;
    row = std::max(0, std::min(ROWS - 1, row + dy));
    col = std::max(0, std::min(COLS - 1, col + dx));
    mCursor = row * COLS + col;
    invalidate();
}

void MemoryView::flip(int index) {
    if (mGameOver || mSecond != -1) return;            // 等待不匹配翻回
    if (index < 0 || index >= COLS * ROWS) return;
    if (mMatched[index] || mRevealed[index]) return;

    mRevealed[index] = true;

    if (mFirst == -1) {
        mFirst = index;
        invalidate();
        return;
    }

    mSecond = index;
    ++mMoves;

    if (mCards[mFirst] == mCards[mSecond]) {
        mMatched[mFirst] = true;
        mMatched[mSecond] = true;
        ++mMatchedPairs;
        mFirst = mSecond = -1;
        if (mMatchedPairs == 8) mGameOver = true;
        notifyState();
        invalidate();
    } else {
        mMismatchMs = 800;      // 展示 0.8 秒后翻回
        notifyState();
        invalidate();
    }
}

void MemoryView::confirm() {
    if (mGameOver) return;
    flip(mCursor);
}

void MemoryView::step(int deltaMs) {
    if (mMismatchMs <= 0) return;
    mMismatchMs -= deltaMs;
    if (mMismatchMs > 0) return;

    mRevealed[mFirst] = false;
    mRevealed[mSecond] = false;
    mFirst = mSecond = -1;
    mMismatchMs = 0;
    invalidate();
}

bool MemoryView::onTouchEvent(cdroid::MotionEvent& evt) {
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
    const double margin = side * 0.05;
    const double gap = side * 0.018;
    const double card = (side - margin * 2.0 - gap * (COLS - 1)) / COLS;
    const double gx = left + margin;
    const double gy = top + margin;

    const int col = static_cast<int>((evt.getX() - gx) / (card + gap));
    const int row = static_cast<int>((evt.getY() - gy) / (card + gap));
    if (col < 0 || col >= COLS || row < 0 || row >= ROWS) return true;

    mCursor = row * COLS + col;
    flip(mCursor);
    invalidate();
    return true;
}

void MemoryView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return;

    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    drawBoardBackground(canvas, left, top, side, side);

    const double margin = side * 0.05;
    const double gap = side * 0.018;
    const double card = (side - margin * 2.0 - gap * (COLS - 1)) / COLS;
    const double gx = left + margin;
    const double gy = top + margin;

    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            const int index = r * COLS + c;
            const double x = gx + c * (card + gap);
            const double y = gy + r * (card + gap);

            drawRoundRect(canvas, x, y, card, card, card * 0.12);

            if (mRevealed[index] || mMatched[index]) {
                const int value = mCards[index] - 1;
                canvas.set_color(kPairColors[value % 8]);
                canvas.fill();
                const std::string symbol(1, static_cast<char>('A' + value));
                drawText(canvas, symbol, static_cast<int>(x), static_cast<int>(y),
                    static_cast<int>(card), static_cast<int>(card), px(34),
                    ARGB_BUTTON_TEXT, "@font/bebas", Gravity::CENTER);
            } else {
                canvas.set_color(ARGB_CARD);
                canvas.fill_preserve();
                canvas.set_color(ARGB_BORDER);
                canvas.set_line_width(px(2));
                canvas.stroke();
                drawText(canvas, "?", static_cast<int>(x), static_cast<int>(y),
                    static_cast<int>(card), static_cast<int>(card), px(30),
                    ARGB_TEXT_DIM, "@font/bebas", Gravity::CENTER);
            }
        }
    }

    if (!mGameOver) {
        const int row = mCursor / COLS;
        const int col = mCursor % COLS;
        const double x = gx + col * (card + gap);
        const double y = gy + row * (card + gap);
        drawRoundRect(canvas, x, y, card, card, card * 0.12);
        canvas.set_color(ARGB_YELLOW);
        canvas.set_line_width(px(3));
        canvas.stroke();
    } else {
        drawOverlay(canvas, left, top, side, side, "YOU WIN", "按回车 / 点击棋盘 重新开始");
    }
}
