/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/tictactoe/tictactoe_view.cc
 * @Description: 井字棋棋盘控件（人机 / 双人对战）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "tictactoe_view.h"
#include "egg_style.h"

#include <algorithm>
#include <cmath>
#include <cstring>

DECLARE_WIDGET(TicTacToeView);

namespace {
    const int kLines[8][3] = {
        { 0, 1, 2 }, { 3, 4, 5 }, { 6, 7, 8 },
        { 0, 3, 6 }, { 1, 4, 7 }, { 2, 5, 8 },
        { 0, 4, 8 }, { 2, 4, 6 },
    };
}

TicTacToeView::TicTacToeView(int w, int h) : View(w, h) {
    reset();
}

TicTacToeView::TicTacToeView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

TicTacToeView::~TicTacToeView() { }

void TicTacToeView::reset() {
    memset(mBoard, 0, sizeof(mBoard));
    mCursor = 4;
    mResult = 0;
    mCurrentPlayer = 1;
    mTouchPending = false;
    notifyState();
    invalidate();
}

void TicTacToeView::setMode(int mode) {
    mMode = (mode == MODE_PVP) ? MODE_PVP : MODE_AI;
    reset();
}

void TicTacToeView::notifyState() {
    if (mOnStateChange) mOnStateChange(mResult);
}

bool TicTacToeView::lineWins(int who) const {
    for (int i = 0; i < 8; ++i) {
        if (mBoard[kLines[i][0]] == who && mBoard[kLines[i][1]] == who
            && mBoard[kLines[i][2]] == who) return true;
    }
    return false;
}

bool TicTacToeView::boardFull() const {
    for (int i = 0; i < 9; ++i)
        if (mBoard[i] == 0) return false;
    return true;
}

void TicTacToeView::moveCursor(int dx, int dy) {
    if (mResult != 0) return;
    int row = mCursor / SIZE;
    int col = mCursor % SIZE;
    row = std::max(0, std::min(SIZE - 1, row + dy));
    col = std::max(0, std::min(SIZE - 1, col + dx));
    mCursor = row * SIZE + col;
    mTouchPending = false;
    invalidate();
}

void TicTacToeView::aiMove() {
    auto findWinningMove = [this](int who) -> int {
        for (int i = 0; i < 9; ++i) {
            if (mBoard[i] != 0) continue;
            mBoard[i] = who;
            const bool win = lineWins(who);
            mBoard[i] = 0;
            if (win) return i;
        }
        return -1;
    };

    int move = findWinningMove(2);      // 电脑先取胜
    if (move < 0) move = findWinningMove(1);  // 再堵玩家
    if (move < 0 && mBoard[4] == 0) move = 4;
    if (move < 0) {
        static const int corners[4] = { 0, 2, 6, 8 };
        for (int i = 0; i < 4 && move < 0; ++i)
            if (mBoard[corners[i]] == 0) move = corners[i];
    }
    if (move < 0) {
        for (int i = 0; i < 9; ++i)
            if (mBoard[i] == 0) {
                move = i;
                break;
            }
    }
    if (move >= 0) mBoard[move] = 2;
}

void TicTacToeView::place(int index) {
    if (mResult != 0 || index < 0 || index >= 9 || mBoard[index] != 0) return;

    mBoard[index] = mCurrentPlayer;
    if (lineWins(mCurrentPlayer)) {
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
        aiMove();           // 电脑执 O
        if (lineWins(2)) {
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
        mCurrentPlayer = 1;
    }

    notifyState();
    invalidate();
}

void TicTacToeView::confirm() {
    if (mResult != 0) return;
    mTouchPending = false;
    place(mCursor);
}

bool TicTacToeView::onTouchEvent(cdroid::MotionEvent& evt) {
    if (evt.getActionMasked() != cdroid::MotionEvent::ACTION_UP) return true;
    if (mResult != 0) {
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

    const int index = row * SIZE + col;
    if (mTouchPending && mCursor == index) {
        // 第二次点击同一格才确认落子，避免误触放错
        mTouchPending = false;
        place(index);
        return true;
    }
    if (mBoard[index] != 0) return true;
    mCursor = index;
    mTouchPending = true;
    invalidate();
    return true;
}

void TicTacToeView::onDraw(cdroid::Canvas& canvas) {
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
            const double pad = side * 0.012;
            drawRoundRect(canvas, x + pad, y + pad, cell - pad * 2.0, cell - pad * 2.0, cell * 0.08);
            canvas.set_color(ARGB_CELL);
            canvas.fill();

            if (mBoard[index] == 1) {
                canvas.save();
                canvas.set_color(ARGB_CYAN);
                canvas.set_line_width(cell * 0.11);
                canvas.set_line_cap(Cairo::Context::LineCap::ROUND);
                const double x0 = x + cell * 0.25;
                const double y0 = y + cell * 0.25;
                const double x1 = x + cell * 0.75;
                const double y1 = y + cell * 0.75;
                canvas.begin_new_path();
                canvas.move_to(x0, y0);
                canvas.line_to(x1, y1);
                canvas.move_to(x1, y0);
                canvas.line_to(x0, y1);
                canvas.stroke();
                canvas.restore();
            } else if (mBoard[index] == 2) {
                canvas.save();
                canvas.set_color(ARGB_PINK);
                canvas.set_line_width(cell * 0.11);
                canvas.begin_new_path();
                canvas.arc(x + cell * 0.5, y + cell * 0.5, cell * 0.27, 0, 2.0 * M_PI);
                canvas.stroke();
                canvas.restore();
            }
        }
    }

    if (mResult == 0) {
        const int row = mCursor / SIZE;
        const int col = mCursor % SIZE;
        const double x = gx + col * cell;
        const double y = gy + row * cell;
        if (mTouchPending) {
            // 待确认落点：绘制半透明预览棋子
            canvas.save();
            canvas.set_color(mCurrentPlayer == 1 ? 0x8839E6FFu : 0x88FF4FA3u);
            canvas.set_line_width(cell * 0.11);
            canvas.set_line_cap(Cairo::Context::LineCap::ROUND);
            if (mCurrentPlayer == 1) {
                canvas.begin_new_path();
                canvas.move_to(x + cell * 0.25, y + cell * 0.25);
                canvas.line_to(x + cell * 0.75, y + cell * 0.75);
                canvas.move_to(x + cell * 0.75, y + cell * 0.25);
                canvas.line_to(x + cell * 0.25, y + cell * 0.75);
                canvas.stroke();
            } else {
                canvas.begin_new_path();
                canvas.arc(x + cell * 0.5, y + cell * 0.5, cell * 0.27, 0, 2.0 * M_PI);
                canvas.stroke();
            }
            canvas.restore();
        }
        drawRoundRect(canvas, x + px(3), y + px(3), cell - px(6), cell - px(6), cell * 0.08);
        canvas.set_color(ARGB_YELLOW);
        canvas.set_line_width(px(3));
        canvas.stroke();
    } else {
        std::string title;
        if (mResult == 1) title = mMode == MODE_AI ? "YOU WIN" : "X WINS";
        else if (mResult == 2) title = mMode == MODE_AI ? "AI WINS" : "O WINS";
        else title = "DRAW";
        drawOverlay(canvas, left, top, side, side, title, "点击棋盘 / 回车 重新开始");
    }
}
