/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/reversi/reversi_view.cc
 * @Description: 翻转棋棋盘控件（人机 / 双人对战）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "reversi_view.h"
#include "egg_style.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

DECLARE_WIDGET(ReversiView);

namespace {
    const int kDirs[4][2] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { 1, -1 } };

    const int kWeight[8][8] = {
        { 100, -20,  10,  5,  5,  10, -20, 100 },
        { -20, -50,  -2, -2, -2,  -2, -50, -20 },
        {  10,  -2,   1,  1,  1,   1,  -2,  10 },
        {   5,  -2,   1,  0,  0,   1,  -2,   5 },
        {   5,  -2,   1,  0,  0,   1,  -2,   5 },
        {  10,  -2,   1,  1,  1,   1,  -2,  10 },
        { -20, -50,  -2, -2, -2,  -2, -50, -20 },
        { 100, -20,  10,  5,  5,  10, -20, 100 },
    };
}

ReversiView::ReversiView(int w, int h) : View(w, h) {
    reset();
}

ReversiView::ReversiView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

ReversiView::~ReversiView() { }

void ReversiView::reset() {
    memset(mBoard, 0, sizeof(mBoard));
    mBoard[3 * SIZE + 3] = 2;
    mBoard[3 * SIZE + 4] = 1;
    mBoard[4 * SIZE + 3] = 1;
    mBoard[4 * SIZE + 4] = 2;
    mCursor = 3 * SIZE + 2;
    mLastMove = -1;
    mResult = 0;
    mCurrentPlayer = 1;
    mPassed = false;
    mTouchPending = false;
    notifyState();
    invalidate();
}

void ReversiView::setMode(int mode) {
    mMode = (mode == MODE_PVP) ? MODE_PVP : MODE_AI;
    reset();
}

void ReversiView::notifyState() {
    if (mOnStateChange) mOnStateChange(mResult);
}

int ReversiView::getScore1() const {
    int n = 0;
    for (int i = 0; i < SIZE * SIZE; ++i)
        if (mBoard[i] == 1) ++n;
    return n;
}

int ReversiView::getScore2() const {
    int n = 0;
    for (int i = 0; i < SIZE * SIZE; ++i)
        if (mBoard[i] == 2) ++n;
    return n;
}

bool ReversiView::canPlace(int r, int c, int who) const {
    if (r < 0 || r >= SIZE || c < 0 || c >= SIZE) return false;
    if (mBoard[r * SIZE + c] != 0) return false;
    const int opp = 3 - who;
    for (int d = 0; d < 4; ++d) {
        int rr = r + kDirs[d][0];
        int cc = c + kDirs[d][1];
        int count = 0;
        while (rr >= 0 && rr < SIZE && cc >= 0 && cc < SIZE
            && mBoard[rr * SIZE + cc] == opp) {
            ++count;
            rr += kDirs[d][0];
            cc += kDirs[d][1];
        }
        if (count > 0 && rr >= 0 && rr < SIZE && cc >= 0 && cc < SIZE
            && mBoard[rr * SIZE + cc] == who) return true;
    }
    return false;
}

bool ReversiView::hasAnyMove(int who) const {
    for (int r = 0; r < SIZE; ++r)
        for (int c = 0; c < SIZE; ++c)
            if (canPlace(r, c, who)) return true;
    return false;
}

void ReversiView::applyMove(int r, int c, int who) {
    const int opp = 3 - who;
    mBoard[r * SIZE + c] = who;
    for (int d = 0; d < 4; ++d) {
        int rr = r + kDirs[d][0];
        int cc = c + kDirs[d][1];
        int count = 0;
        while (rr >= 0 && rr < SIZE && cc >= 0 && cc < SIZE
            && mBoard[rr * SIZE + cc] == opp) {
            ++count;
            rr += kDirs[d][0];
            cc += kDirs[d][1];
        }
        if (count > 0 && rr >= 0 && rr < SIZE && cc >= 0 && cc < SIZE
            && mBoard[rr * SIZE + cc] == who) {
            rr = r + kDirs[d][0];
            cc = c + kDirs[d][1];
            for (int k = 0; k < count; ++k) {
                mBoard[rr * SIZE + cc] = who;
                rr += kDirs[d][0];
                cc += kDirs[d][1];
            }
        }
    }
    mLastMove = r * SIZE + c;
}

void ReversiView::finishByCount() {
    const int s1 = getScore1();
    const int s2 = getScore2();
    mResult = (s1 == s2) ? 3 : (s1 > s2 ? 1 : 2);
    mPassed = false;
    notifyState();
    invalidate();
}

void ReversiView::advanceTurn() {
    if (mResult != 0) return;
    const int next = 3 - mCurrentPlayer;
    const int other = mCurrentPlayer;
    if (hasAnyMove(next)) {
        mCurrentPlayer = next;
        mPassed = false;
    } else if (hasAnyMove(other)) {
        mCurrentPlayer = other;
        mPassed = true;
    } else {
        finishByCount();
        return;
    }
    notifyState();
    invalidate();

    if (mResult == 0 && mMode == MODE_AI && mCurrentPlayer == 2) {
        aiMove();
    }
}

void ReversiView::aiMove() {
    int bestR = -1;
    int bestC = -1;
    int bestScore = -1000000;
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            if (!canPlace(r, c, 2)) continue;
            int flips = 0;
            for (int d = 0; d < 4; ++d) {
                int rr = r + kDirs[d][0];
                int cc = c + kDirs[d][1];
                int count = 0;
                while (rr >= 0 && rr < SIZE && cc >= 0 && cc < SIZE
                    && mBoard[rr * SIZE + cc] == 1) {
                    ++count;
                    rr += kDirs[d][0];
                    cc += kDirs[d][1];
                }
                if (count > 0 && rr >= 0 && rr < SIZE && cc >= 0 && cc < SIZE
                    && mBoard[rr * SIZE + cc] == 2) flips += count;
            }
            const int score = kWeight[r][c] + flips * 3;
            if (score > bestScore) {
                bestScore = score;
                bestR = r;
                bestC = c;
            }
        }
    }
    if (bestR < 0) {
        advanceTurn();
        return;
    }
    applyMove(bestR, bestC, 2);
    advanceTurn();
}

void ReversiView::place(int r, int c) {
    if (mResult != 0) return;
    if (mMode == MODE_AI && mCurrentPlayer != 1) return;
    if (!canPlace(r, c, mCurrentPlayer)) return;
    applyMove(r, c, mCurrentPlayer);
    advanceTurn();
}

void ReversiView::moveCursor(int dx, int dy) {
    if (mResult != 0) return;
    int row = mCursor / SIZE;
    int col = mCursor % SIZE;
    row = std::max(0, std::min(SIZE - 1, row + dy));
    col = std::max(0, std::min(SIZE - 1, col + dx));
    mCursor = row * SIZE + col;
    mTouchPending = false;
    invalidate();
}

void ReversiView::confirm() {
    if (mResult != 0) return;
    mTouchPending = false;
    place(mCursor / SIZE, mCursor % SIZE);
}

bool ReversiView::onTouchEvent(cdroid::MotionEvent& evt) {
    if (evt.getActionMasked() != cdroid::MotionEvent::ACTION_UP) return true;
    if (mResult != 0) {
        reset();
        return true;
    }
    if (mMode == MODE_AI && mCurrentPlayer != 1) return true;
    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return true;
    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.04;
    const double cell = (side - margin * 2.0) / SIZE;
    const double x = evt.getX() - (left + margin);
    const double y = evt.getY() - (top + margin);
    if (x < 0 || y < 0 || x >= cell * SIZE || y >= cell * SIZE) return true;
    const int col = static_cast<int>(x / cell);
    const int row = static_cast<int>(y / cell);
    if (!canPlace(row, col, mCurrentPlayer)) return true;
    const int index = row * SIZE + col;
    if (mTouchPending && mCursor == index) {
        // 第二次点击同一位置才确认落子，避免误触放错
        mTouchPending = false;
        place(row, col);
        invalidate();
        return true;
    }
    mCursor = index;
    mTouchPending = true;
    invalidate();
    return true;
}

void ReversiView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return;
    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.04;
    const double cell = (side - margin * 2.0) / SIZE;
    const double gx = left + margin;
    const double gy = top + margin;

    drawBoardBackground(canvas, left, top, side, side);

    // 棋盘格
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            const double x = gx + c * cell;
            const double y = gy + r * cell;
            canvas.rectangle(static_cast<int>(x), static_cast<int>(y),
                static_cast<int>(std::ceil(cell)), static_cast<int>(std::ceil(cell)));
            canvas.set_color(((r + c) & 1) ? ARGB_PANEL : ARGB_CELL);
            canvas.fill_preserve();
            canvas.set_color(ARGB_GRID_LINE);
            canvas.set_line_width(1.0);
            canvas.stroke();
        }
    }

    // 合法落点提示
    if (mResult == 0 && !(mMode == MODE_AI && mCurrentPlayer != 1)) {
        for (int r = 0; r < SIZE; ++r) {
            for (int c = 0; c < SIZE; ++c) {
                if (!canPlace(r, c, mCurrentPlayer)) continue;
                canvas.begin_new_path();
                canvas.arc(gx + (c + 0.5) * cell, gy + (r + 0.5) * cell,
                    cell * 0.13, 0, 2.0 * M_PI);
                canvas.set_color(ARGB_YELLOW);
                canvas.fill();
            }
        }
    }

    // 棋子
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            const int who = mBoard[r * SIZE + c];
            if (who == 0) continue;
            const double cx = gx + (c + 0.5) * cell;
            const double cy = gy + (r + 0.5) * cell;
            const double radius = cell * 0.40;
            canvas.begin_new_path();
            canvas.arc(cx, cy, radius, 0, 2.0 * M_PI);
            canvas.set_color(who == 1 ? ARGB_CYAN : ARGB_PINK);
            canvas.fill_preserve();
            canvas.set_color(who == 1 ? ARGB_BORDER_BRIGHT : ARGB_TEXT);
            canvas.set_line_width(std::max(1.0, cell * 0.08));
            canvas.stroke();
            canvas.begin_new_path();
            canvas.arc(cx - radius * 0.30, cy - radius * 0.30,
                radius * 0.26, 0, 2.0 * M_PI);
            canvas.set_color(0x66FFFFFFu);
            canvas.fill();
        }
    }

    if (mResult == 0) {
        const int r = mCursor / SIZE;
        const int c = mCursor % SIZE;
        if (mTouchPending) {
            // 待确认落点：显示半透明预览棋子
            const double cx = gx + (c + 0.5) * cell;
            const double cy = gy + (r + 0.5) * cell;
            const double radius = cell * 0.40;
            canvas.begin_new_path();
            canvas.arc(cx, cy, radius, 0, 2.0 * M_PI);
            canvas.set_color(mCurrentPlayer == 1 ? 0x8839E6FFu : 0x88FF4FA3u);
            canvas.fill_preserve();
            canvas.set_color(ARGB_YELLOW);
            canvas.set_line_width(std::max(1.0, cell * 0.06));
            canvas.stroke();
        }
        drawRoundRect(canvas, gx + c * cell + cell * 0.04, gy + r * cell + cell * 0.04,
            cell * 0.92, cell * 0.92, cell * 0.10);
        canvas.set_color(ARGB_YELLOW);
        canvas.set_line_width(std::max(2.0, cell * 0.07));
        canvas.stroke();
    } else {
        std::string title;
        if (mResult == 3) title = "DRAW";
        else if (mMode == MODE_AI) title = mResult == 1 ? "YOU WIN" : "AI WINS";
        else title = mResult == 1 ? "X WINS" : "O WINS";
        drawOverlay(canvas, left, top, side, side, title, "点击棋盘 / 回车 重新开始");
    }
}
