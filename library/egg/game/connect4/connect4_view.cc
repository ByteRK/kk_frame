/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/connect4/connect4_view.cc
 * @Description: 四子棋棋盘控件（重力落子，人机 / 双人对战）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "connect4_view.h"
#include "egg_style.h"

#include <algorithm>
#include <cmath>
#include <cstring>

DECLARE_WIDGET(Connect4View);

namespace {
    const int kDirs[4][2] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { 1, -1 } };
}

Connect4View::Connect4View(int w, int h) : View(w, h) {
    reset();
}

Connect4View::Connect4View(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

Connect4View::~Connect4View() { }

void Connect4View::reset() {
    memset(mBoard, 0, sizeof(mBoard));
    mCursor = COLS / 2;
    mResult = 0;
    mCurrentPlayer = 1;
    mTouchPending = false;
    notifyState();
    invalidate();
}

void Connect4View::setMode(int mode) {
    mMode = (mode == MODE_PVP) ? MODE_PVP : MODE_AI;
    reset();
}

void Connect4View::notifyState() {
    if (mOnStateChange) mOnStateChange(mResult);
}

bool Connect4View::boardFull() const {
    for (int i = 0; i < ROWS * COLS; ++i)
        if (mBoard[i] == 0) return false;
    return true;
}

int Connect4View::dropRow(int col) const {
    if (col < 0 || col >= COLS) return -1;
    for (int r = ROWS - 1; r >= 0; --r)
        if (mBoard[r * COLS + col] == 0) return r;
    return -1;
}

bool Connect4View::checkWin(int r, int c, int who) const {
    for (int d = 0; d < 4; ++d) {
        int count = 1;
        for (int sign = -1; sign <= 1; sign += 2) {
            int rr = r + kDirs[d][0] * sign;
            int cc = c + kDirs[d][1] * sign;
            while (rr >= 0 && rr < ROWS && cc >= 0 && cc < COLS
                && mBoard[rr * COLS + cc] == who) {
                ++count;
                rr += kDirs[d][0] * sign;
                cc += kDirs[d][1] * sign;
            }
        }
        if (count >= 4) return true;
    }
    return false;
}

int Connect4View::aiChooseCol() {
    // 1. 自己能赢的列
    for (int c = 0; c < COLS; ++c) {
        const int r = dropRow(c);
        if (r < 0) continue;
        mBoard[r * COLS + c] = 2;
        const bool win = checkWin(r, c, 2);
        mBoard[r * COLS + c] = 0;
        if (win) return c;
    }
    // 2. 堵住对手能赢的列
    for (int c = 0; c < COLS; ++c) {
        const int r = dropRow(c);
        if (r < 0) continue;
        mBoard[r * COLS + c] = 1;
        const bool win = checkWin(r, c, 1);
        mBoard[r * COLS + c] = 0;
        if (win) return c;
    }
    // 3. 启发式：居中 + 制造威胁 - 给对手留机会
    int bestCol = -1;
    int bestScore = -1000000;
    for (int c = 0; c < COLS; ++c) {
        const int r = dropRow(c);
        if (r < 0) continue;
        mBoard[r * COLS + c] = 2;

        int ownThreats = 0;
        int oppThreats = 0;
        for (int cc = 0; cc < COLS; ++cc) {
            const int rr = dropRow(cc);
            if (rr < 0) continue;
            mBoard[rr * COLS + cc] = 2;
            if (checkWin(rr, cc, 2)) ++ownThreats;
            mBoard[rr * COLS + cc] = 0;
        }
        for (int cc = 0; cc < COLS; ++cc) {
            const int rr = dropRow(cc);
            if (rr < 0) continue;
            mBoard[rr * COLS + cc] = 1;
            if (checkWin(rr, cc, 1)) ++oppThreats;
            mBoard[rr * COLS + cc] = 0;
        }

        int score = 10 - std::abs(c - COLS / 2) * 2;
        score += ownThreats * 50 - oppThreats * 90;
        mBoard[r * COLS + c] = 0;

        if (score > bestScore) {
            bestScore = score;
            bestCol = c;
        }
    }
    if (bestCol < 0) {
        for (int c = 0; c < COLS; ++c)
            if (dropRow(c) >= 0) return c;
    }
    return bestCol;
}

void Connect4View::drop(int col) {
    if (mResult != 0 || col < 0 || col >= COLS) return;
    const int row = dropRow(col);
    if (row < 0) return;

    mBoard[row * COLS + col] = mCurrentPlayer;
    if (checkWin(row, col, mCurrentPlayer)) {
        mResult = mCurrentPlayer;
        notifyState();
        invalidate();
        return;
    }
    if (boardFull()) {
        mResult = 3;
        notifyState();
        invalidate();
        return;
    }

    mCurrentPlayer = (mCurrentPlayer == 1) ? 2 : 1;
    if (mMode == MODE_AI && mCurrentPlayer == 2) {
        const int aiCol = aiChooseCol();
        if (aiCol >= 0) {
            const int ar = dropRow(aiCol);
            if (ar >= 0) {
                mBoard[ar * COLS + aiCol] = 2;
                if (checkWin(ar, aiCol, 2)) {
                    mResult = 2;
                    notifyState();
                    invalidate();
                    return;
                }
                if (boardFull()) {
                    mResult = 3;
                    notifyState();
                    invalidate();
                    return;
                }
            }
        }
        mCurrentPlayer = 1;
    }
    notifyState();
    invalidate();
}

void Connect4View::moveCursor(int dx) {
    if (mResult != 0) return;
    mCursor = std::max(0, std::min(COLS - 1, mCursor + dx));
    mTouchPending = false;
    invalidate();
}

void Connect4View::confirm() {
    if (mResult != 0) return;
    mTouchPending = false;
    drop(mCursor);
}

bool Connect4View::onTouchEvent(cdroid::MotionEvent& evt) {
    if (evt.getActionMasked() != cdroid::MotionEvent::ACTION_UP) return true;
    if (mResult != 0) {
        reset();
        return true;
    }
    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return true;
    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.04;
    const double cellW = (side - margin * 2.0) / COLS;
    const double cellH = (side - margin * 2.0) / ROWS;
    const double x = evt.getX() - (left + margin);
    const double y = evt.getY() - (top + margin);
    if (x < 0 || y < 0 || x >= cellW * COLS || y >= cellH * ROWS) return true;
    const int col = std::max(0, std::min(COLS - 1, static_cast<int>(x / cellW)));
    if (mTouchPending && mCursor == col) {
        // 第二次点击同一列才确认落子，避免误触放错
        mTouchPending = false;
        drop(col);
        return true;
    }
    if (dropRow(col) < 0) return true;      // 该列已满，不作为待落点
    mCursor = col;
    mTouchPending = true;
    invalidate();
    return true;
}

void Connect4View::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return;
    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.04;
    const double cellW = (side - margin * 2.0) / COLS;
    const double cellH = (side - margin * 2.0) / ROWS;
    const double radius = std::min(cellW, cellH) * 0.38;
    const double gx = left + margin;
    const double gy = top + margin;

    drawBoardBackground(canvas, left, top, side, side);

    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            const double cx = gx + (c + 0.5) * cellW;
            const double cy = gy + (r + 0.5) * cellH;
            const int who = mBoard[r * COLS + c];
            canvas.begin_new_path();
            canvas.arc(cx, cy, radius, 0, 2.0 * M_PI);
            if (who == 0) {
                canvas.set_color(ARGB_BG_TOP);
                canvas.fill_preserve();
                canvas.set_color(ARGB_BORDER);
                canvas.set_line_width(std::max(1.0, side * 0.004));
                canvas.stroke();
            } else {
                canvas.set_color(who == 1 ? ARGB_CYAN : ARGB_PINK);
                canvas.fill_preserve();
                canvas.set_color(who == 1 ? ARGB_BORDER_BRIGHT : ARGB_TEXT);
                canvas.set_line_width(std::max(1.0, side * 0.004));
                canvas.stroke();
            }
        }
    }

    if (mResult == 0) {
        drawRoundRect(canvas, gx + mCursor * cellW + cellW * 0.06, gy,
            cellW - cellW * 0.12, cellH * ROWS, cellW * 0.12);
        canvas.set_color(ARGB_YELLOW);
        canvas.set_line_width(std::max(2.0, side * 0.006));
        canvas.stroke();
        if (mTouchPending) {
            // 待确认落点：在落点行显示半透明预览棋子
            const int row = dropRow(mCursor);
            if (row >= 0) {
                const double cx = gx + (mCursor + 0.5) * cellW;
                const double cy = gy + (row + 0.5) * cellH;
                canvas.begin_new_path();
                canvas.arc(cx, cy, radius, 0, 2.0 * M_PI);
                canvas.set_color(mCurrentPlayer == 1 ? 0x8839E6FFu : 0x88FF4FA3u);
                canvas.fill_preserve();
                canvas.set_color(ARGB_YELLOW);
                canvas.set_line_width(std::max(1.0, side * 0.004));
                canvas.stroke();
            }
        }
    } else {
        std::string title;
        if (mResult == 3) title = "DRAW";
        else if (mMode == MODE_AI) title = mResult == 1 ? "YOU WIN" : "AI WINS";
        else title = mResult == 1 ? "X WINS" : "O WINS";
        drawOverlay(canvas, left, top, side, side, title, "点击棋盘 / 回车 重新开始");
    }
}
