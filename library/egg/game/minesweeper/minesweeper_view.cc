/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/minesweeper/minesweeper_view.cc
 * @Description: 扫雷棋盘控件（点击翻开，长按插旗）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "minesweeper_view.h"
#include "egg_style.h"

#include <core/systemclock.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <random>
#include <string>
#include <vector>

DECLARE_WIDGET(MinesweeperView);

namespace {

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

} // namespace

MinesweeperView::MinesweeperView(int w, int h) : View(w, h) {
    reset();
}

MinesweeperView::MinesweeperView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

MinesweeperView::~MinesweeperView() { }

void MinesweeperView::reset() {
    memset(mMines, 0, sizeof(mMines));
    memset(mRevealed, 0, sizeof(mRevealed));
    memset(mFlagged, 0, sizeof(mFlagged));
    memset(mAdjacent, 0, sizeof(mAdjacent));
    mCursor = (ROWS / 2) * COLS + COLS / 2;
    mFlagCount = 0;
    mRevealedCount = 0;
    mResult = PLAYING;
    mSeconds = 0;
    mExploded = -1;
    mStarted = false;
    mPressing = false;
    mLongFired = false;
    mPressCell = -1;
    notifyState();
    invalidate();
}

void MinesweeperView::notifyState() {
    if (mOnStateChange) mOnStateChange(getFlagsLeft(), mSeconds, mResult);
}

void MinesweeperView::placeMines(int safeIndex) {
    const int sr = safeIndex / COLS;
    const int sc = safeIndex % COLS;
    std::vector<int> candidates;
    for (int i = 0; i < ROWS * COLS; ++i) {
        const int r = i / COLS;
        const int c = i % COLS;
        // 首点及其周围九宫格均安全，保证第一下不会踩雷
        if (std::abs(r - sr) <= 1 && std::abs(c - sc) <= 1) continue;
        candidates.push_back(i);
    }
    std::shuffle(candidates.begin(), candidates.end(), randomEngine());
    const int count = std::min<int>(MINES, static_cast<int>(candidates.size()));
    for (int i = 0; i < count; ++i) mMines[candidates[i]] = true;

    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            int n = 0;
            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    if (dr == 0 && dc == 0) continue;
                    if (inBoard(r + dr, c + dc) && mMines[(r + dr) * COLS + (c + dc)]) ++n;
                }
            }
            mAdjacent[r * COLS + c] = n;
        }
    }
}

void MinesweeperView::floodReveal(int start) {
    std::vector<int> stack;
    stack.push_back(start);
    while (!stack.empty()) {
        const int idx = stack.back();
        stack.pop_back();
        if (mRevealed[idx] || mFlagged[idx] || mMines[idx]) continue;

        mRevealed[idx] = true;
        ++mRevealedCount;
        if (mAdjacent[idx] == 0) {
            const int r = idx / COLS;
            const int c = idx % COLS;
            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    if (dr == 0 && dc == 0) continue;
                    if (!inBoard(r + dr, c + dc)) continue;
                    const int n = (r + dr) * COLS + (c + dc);
                    if (!mRevealed[n] && !mFlagged[n] && !mMines[n]) stack.push_back(n);
                }
            }
        }
    }
}

void MinesweeperView::checkWin() {
    if (mResult != PLAYING) return;
    if (mRevealedCount < ROWS * COLS - MINES) return;

    mResult = WON;
    // 胜利后把剩余地雷全部插旗
    for (int i = 0; i < ROWS * COLS; ++i) {
        if (mMines[i] && !mFlagged[i]) {
            mFlagged[i] = true;
            ++mFlagCount;
        }
    }
}

void MinesweeperView::reveal(int index) {
    if (mResult != PLAYING || index < 0 || index >= ROWS * COLS) return;
    if (mRevealed[index] || mFlagged[index]) return;

    if (!mStarted) {
        placeMines(index);
        mStarted = true;
    }
    if (mMines[index]) {
        mRevealed[index] = true;
        mExploded = index;
        mResult = LOST;
        notifyState();
        invalidate();
        return;
    }

    floodReveal(index);
    checkWin();
    notifyState();
    invalidate();
}

void MinesweeperView::flag(int index) {
    if (mResult != PLAYING || index < 0 || index >= ROWS * COLS) return;
    if (mRevealed[index]) return;
    if (!mFlagged[index] && mFlagCount >= MINES) return;

    mFlagged[index] = !mFlagged[index];
    mFlagCount += mFlagged[index] ? 1 : -1;
    notifyState();
    invalidate();
}

void MinesweeperView::moveCursor(int dx, int dy) {
    if (mResult != PLAYING) return;
    int row = mCursor / COLS;
    int col = mCursor % COLS;
    row = std::max(0, std::min(ROWS - 1, row + dy));
    col = std::max(0, std::min(COLS - 1, col + dx));
    mCursor = row * COLS + col;
    invalidate();
}

void MinesweeperView::confirm() {
    if (mResult != PLAYING) return;
    reveal(mCursor);
}

void MinesweeperView::toggleFlag() {
    flag(mCursor);
}

void MinesweeperView::tickSecond() {
    if (!mStarted || mResult != PLAYING) return;
    ++mSeconds;
    notifyState();
}

bool MinesweeperView::pollLongPress() {
    if (!mPressing || mLongFired || mPressCell < 0 || mResult != PLAYING) return false;
    const int64_t now = cdroid::SystemClock::uptimeMillis();
    if (now - mDownTime < LONG_PRESS_MS) return false;

    mLongFired = true;
    const int index = mPressCell;
    mPressCell = -1;
    flag(index);
    return true;
}

int MinesweeperView::cellAt(float x, float y) const {
    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return -1;

    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.035;
    const double gap = side * 0.008;
    const double cell = (side - margin * 2.0 - gap * (COLS - 1)) / COLS;
    if (cell <= 0) return -1;

    const double x0 = x - (left + margin);
    const double y0 = y - (top + margin);
    if (x0 < 0 || y0 < 0) return -1;
    const int col = static_cast<int>(x0 / (cell + gap));
    const int row = static_cast<int>(y0 / (cell + gap));
    if (row < 0 || row >= ROWS || col < 0 || col >= COLS) return -1;

    const double inX = x0 - col * (cell + gap);
    const double inY = y0 - row * (cell + gap);
    if (inX > cell || inY > cell) return -1;
    return row * COLS + col;
}

bool MinesweeperView::onTouchEvent(cdroid::MotionEvent& evt) {
    switch (evt.getAction()) {
    case cdroid::MotionEvent::ACTION_DOWN: {
        if (mResult != PLAYING) return true;
        mDownX = evt.getX();
        mDownY = evt.getY();
        mDownTime = cdroid::SystemClock::uptimeMillis();
        mPressCell = cellAt(mDownX, mDownY);
        mPressing = mPressCell >= 0;
        mLongFired = false;
        return true;
    }
    case cdroid::MotionEvent::ACTION_MOVE: {
        if (mPressing && !mLongFired) {
            const float dx = evt.getX() - mDownX;
            const float dy = evt.getY() - mDownY;
            const float limit = std::max(16.f,
                std::min(getWidth(), getHeight()) * 0.06f);
            if (dx * dx + dy * dy > limit * limit) {
                mPressing = false;
                mPressCell = -1;
            }
        }
        return true;
    }
    case cdroid::MotionEvent::ACTION_UP: {
        if (mResult != PLAYING) {
            reset();
            return true;
        }
        if (mPressing && !mLongFired) {
            const int cell = cellAt(evt.getX(), evt.getY());
            if (cell >= 0 && cell == mPressCell) {
                mCursor = cell;
                reveal(cell);
            }
        }
        mPressing = false;
        mLongFired = false;
        mPressCell = -1;
        return true;
    }
    case cdroid::MotionEvent::ACTION_CANCEL:
        mPressing = false;
        mLongFired = false;
        mPressCell = -1;
        return true;
    default:
        return true;
    }
}

void MinesweeperView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return;

    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.035;
    const double gap = side * 0.008;
    const double cell = (side - margin * 2.0 - gap * (COLS - 1)) / COLS;
    if (cell <= 0) return;
    const double gx = left + margin;
    const double gy = top + margin;

    drawBoardBackground(canvas, left, top, side, side);

    static const uint32_t numberColors[9] = {
        ARGB_TEXT, ARGB_CYAN, ARGB_GREEN, ARGB_PINK, ARGB_PURPLE,
        ARGB_ORANGE, ARGB_YELLOW, ARGB_BLUE, ARGB_TEXT,
    };

    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            const int idx = r * COLS + c;
            const double x = gx + c * (cell + gap);
            const double y = gy + r * (cell + gap);
            const bool showMine = (mResult == LOST) && mMines[idx] && !mFlagged[idx];

            drawRoundRect(canvas, x, y, cell, cell, cell * 0.14);
            if (!mRevealed[idx] && !showMine) {
                canvas.set_color(ARGB_CELL);
                canvas.fill_preserve();
                canvas.set_color(ARGB_BORDER);
                canvas.set_line_width(std::max(1.0, side * 0.0025));
                canvas.stroke();

                if (mFlagged[idx]) {
                    const double cx = x + cell * 0.38;
                    const double cy = y + cell * 0.5;
                    const double lineW = std::max(2.0, cell * 0.07);
                    canvas.set_color(ARGB_TEXT);
                    canvas.set_line_width(lineW);
                    canvas.begin_new_path();
                    canvas.move_to(cx, cy + cell * 0.25);
                    canvas.line_to(cx, cy - cell * 0.25);
                    canvas.stroke();
                    canvas.begin_new_path();
                    canvas.move_to(cx, cy - cell * 0.25);
                    canvas.line_to(cx + cell * 0.27, cy - cell * 0.11);
                    canvas.line_to(cx, cy + cell * 0.03);
                    canvas.close_path();
                    canvas.set_color(ARGB_PINK);
                    canvas.fill();
                    canvas.begin_new_path();
                    canvas.move_to(cx - cell * 0.12, cy + cell * 0.25);
                    canvas.line_to(cx + cell * 0.14, cy + cell * 0.25);
                    canvas.set_color(ARGB_TEXT);
                    canvas.set_line_width(lineW);
                    canvas.stroke();
                }
            } else {
                const bool exploded = (idx == mExploded);
                canvas.set_color(exploded ? 0x66FF4FA3u : ARGB_PANEL);
                canvas.fill_preserve();
                canvas.set_color(ARGB_GRID_LINE);
                canvas.set_line_width(1.0);
                canvas.stroke();

                if (mMines[idx]) {
                    const double cx = x + cell * 0.5;
                    const double cy = y + cell * 0.5;
                    const double radius = cell * 0.20;
                    canvas.set_color(exploded ? ARGB_PINK : ARGB_TEXT_DIM);
                    canvas.begin_new_path();
                    canvas.arc(cx, cy, radius, 0, 2.0 * M_PI);
                    canvas.fill();
                    canvas.set_line_width(std::max(1.0, cell * 0.05));
                    canvas.begin_new_path();
                    for (int k = 0; k < 4; ++k) {
                        const double ang = k * M_PI / 4.0;
                        const double dx = std::cos(ang) * radius * 1.55;
                        const double dy = std::sin(ang) * radius * 1.55;
                        canvas.move_to(cx - dx, cy - dy);
                        canvas.line_to(cx + dx, cy + dy);
                    }
                    canvas.stroke();
                } else if (mAdjacent[idx] > 0) {
                    const int num = mAdjacent[idx];
                    drawText(canvas, std::to_string(num),
                        static_cast<int>(x), static_cast<int>(y),
                        static_cast<int>(cell), static_cast<int>(cell),
                        static_cast<int>(cell * 0.55), numberColors[num],
                        "@font/bold", Gravity::CENTER);
                }
            }
        }
    }

    if (mResult == PLAYING) {
        const int r = mCursor / COLS;
        const int c = mCursor % COLS;
        const double x = gx + c * (cell + gap);
        const double y = gy + r * (cell + gap);
        drawRoundRect(canvas, x + cell * 0.03, y + cell * 0.03,
            cell - cell * 0.06, cell - cell * 0.06, cell * 0.12);
        canvas.set_color(ARGB_YELLOW);
        canvas.set_line_width(std::max(2.0, cell * 0.055));
        canvas.stroke();
    } else {
        drawOverlay(canvas, left, top, side, side,
            mResult == WON ? "YOU WIN" : "BOOM",
            "点击棋盘 / 回车 重新开始");
    }
}
