/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/gomoku/gomoku_view.cc
 * @Description: 五子棋棋盘控件（人机 / 双人对战，简单启发式 AI）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "gomoku_view.h"
#include "egg_style.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

DECLARE_WIDGET(GomokuView);

namespace {
    const int kDirs[4][2] = { { 1, 0 }, { 0, 1 }, { 1, 1 }, { 1, -1 } };
}

GomokuView::GomokuView(int w, int h) : View(w, h) {
    reset();
}

GomokuView::GomokuView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

GomokuView::~GomokuView() { }

void GomokuView::reset() {
    memset(mBoard, 0, sizeof(mBoard));
    mWinCells.clear();
    mCursor = (SIZE / 2) * SIZE + SIZE / 2;
    mLastMove = -1;
    mResult = 0;
    mCurrentPlayer = 1;
    mTouchPending = false;
    notifyState();
    invalidate();
}

void GomokuView::setMode(int mode) {
    mMode = (mode == MODE_PVP) ? MODE_PVP : MODE_AI;
    reset();
}

void GomokuView::notifyState() {
    if (mOnStateChange) mOnStateChange(mResult);
}

bool GomokuView::boardFull() const {
    for (int i = 0; i < SIZE * SIZE; ++i)
        if (mBoard[i] == 0) return false;
    return true;
}

void GomokuView::moveCursor(int dx, int dy) {
    if (mResult != 0) return;
    int row = mCursor / SIZE;
    int col = mCursor % SIZE;
    row = std::max(0, std::min(SIZE - 1, row + dy));
    col = std::max(0, std::min(SIZE - 1, col + dx));
    mCursor = row * SIZE + col;
    mTouchPending = false;
    invalidate();
}

bool GomokuView::hasNeighbor(int r, int c, int dist) const {
    for (int dr = -dist; dr <= dist; ++dr) {
        for (int dc = -dist; dc <= dist; ++dc) {
            if (dr == 0 && dc == 0) continue;
            if (inBoard(r + dr, c + dc) && at(r + dr, c + dc) != 0) return true;
        }
    }
    return false;
}

bool GomokuView::checkWin(int r, int c, int who, std::vector<int>& line) const {
    for (int d = 0; d < 4; ++d) {
        const int dr = kDirs[d][0];
        const int dc = kDirs[d][1];
        std::vector<int> neg;
        std::vector<int> pos;
        for (int sign = -1; sign <= 1; sign += 2) {
            int rr = r + dr * sign;
            int cc = c + dc * sign;
            while (inBoard(rr, cc) && at(rr, cc) == who) {
                if (sign < 0) neg.push_back(rr * SIZE + cc);
                else pos.push_back(rr * SIZE + cc);
                rr += dr * sign;
                cc += dc * sign;
            }
        }
        if (static_cast<int>(neg.size() + pos.size()) + 1 >= WIN_LEN) {
            std::reverse(neg.begin(), neg.end());
            line.clear();
            line.insert(line.end(), neg.begin(), neg.end());
            line.push_back(r * SIZE + c);
            line.insert(line.end(), pos.begin(), pos.end());
            return true;
        }
    }
    return false;
}

/// @brief 评估在空位落子后的攻击价值（扫描经过该点的所有 5 格窗口）
int GomokuView::evaluatePoint(int r, int c, int who) const {
    int total = 0;
    for (int d = 0; d < 4; ++d) {
        const int dr = kDirs[d][0];
        const int dc = kDirs[d][1];
        for (int offset = -4; offset <= 0; ++offset) {
            int mine = 0;
            bool blocked = false;
            for (int k = 0; k < 5; ++k) {
                const int rr = r + dr * (offset + k);
                const int cc = c + dc * (offset + k);
                if (!inBoard(rr, cc)) {
                    blocked = true;
                    break;
                }
                if (rr == r && cc == c) {
                    ++mine;
                    continue;
                }
                const int v = at(rr, cc);
                if (v == who) ++mine;
                else if (v != 0) {
                    blocked = true;
                    break;
                }
            }
            if (blocked) continue;
            switch (mine) {
            case 5: total += 1000000; break;
            case 4: total += 50000; break;
            case 3: total += 3000; break;
            case 2: total += 200; break;
            case 1: total += 10; break;
            default: break;
            }
        }
    }
    return total;
}

int GomokuView::aiMove() {
    int winR = -1, winC = -1;
    int blockR = -1, blockC = -1;
    int bestR = -1, bestC = -1;
    long long bestScore = -1;

    bool hasStone = false;
    for (int i = 0; i < SIZE * SIZE; ++i) {
        if (mBoard[i] != 0) {
            hasStone = true;
            break;
        }
    }
    if (!hasStone) {
        const int center = (SIZE / 2) * SIZE + SIZE / 2;
        mBoard[center] = 2;
        return center;
    }

    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            if (at(r, c) != 0) continue;
            if (!hasNeighbor(r, c, 2)) continue;
            const int offense = evaluatePoint(r, c, 2);
            const int defense = evaluatePoint(r, c, 1);
            if (offense >= 1000000 && winR < 0) {
                winR = r;
                winC = c;
            }
            if (defense >= 1000000 && blockR < 0) {
                blockR = r;
                blockC = c;
            }
            long long score = static_cast<long long>(offense) * 10
                + static_cast<long long>(defense) * 9;
            score += 14 - (std::abs(r - SIZE / 2) + std::abs(c - SIZE / 2));
            if (score > bestScore) {
                bestScore = score;
                bestR = r;
                bestC = c;
            }
        }
    }

    if (winR >= 0) {
        bestR = winR;
        bestC = winC;
    } else if (blockR >= 0) {
        bestR = blockR;
        bestC = blockC;
    }
    if (bestR < 0) {
        for (int i = 0; i < SIZE * SIZE; ++i) {
            if (mBoard[i] == 0) {
                bestR = i / SIZE;
                bestC = i % SIZE;
                break;
            }
        }
    }
    if (bestR < 0) return -1;
    mBoard[bestR * SIZE + bestC] = 2;
    return bestR * SIZE + bestC;
}

void GomokuView::place(int r, int c) {
    if (mResult != 0 || !inBoard(r, c) || at(r, c) != 0) return;

    mBoard[r * SIZE + c] = mCurrentPlayer;
    mLastMove = r * SIZE + c;
    mWinCells.clear();

    std::vector<int> line;
    if (checkWin(r, c, mCurrentPlayer, line)) {
        mWinCells = line;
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
        const int aiIndex = aiMove();
        if (aiIndex >= 0) {
            mLastMove = aiIndex;
            const int ar = aiIndex / SIZE;
            const int ac = aiIndex % SIZE;
            if (checkWin(ar, ac, 2, line)) {
                mWinCells = line;
                mResult = 2;
                notifyState();
                invalidate();
                return;
            }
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

void GomokuView::confirm() {
    if (mResult != 0) return;
    const int r = mCursor / SIZE;
    const int c = mCursor % SIZE;
    if (mMode == MODE_AI && mCurrentPlayer != 1) return;
    mTouchPending = false;
    place(r, c);
}

bool GomokuView::onTouchEvent(cdroid::MotionEvent& evt) {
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
    const double margin = side * 0.055;
    const double span = side - margin * 2.0;
    const double cell = span / (SIZE - 1);
    if (cell <= 0) return true;

    const double x = evt.getX() - (left + margin);
    const double y = evt.getY() - (top + margin);
    const int col = static_cast<int>(std::lround(x / cell));
    const int row = static_cast<int>(std::lround(y / cell));
    if (!inBoard(row, col)) return true;

    const int index = row * SIZE + col;
    if (mTouchPending && mCursor == index) {
        // 第二次点击同一位置才确认落子，避免误触放错
        mTouchPending = false;
        place(row, col);
        return true;
    }
    if (at(row, col) != 0) return true;     // 已有棋子的位置不作为待落点
    mCursor = index;
    mTouchPending = true;
    invalidate();
    return true;
}

void GomokuView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return;

    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.055;
    const double span = side - margin * 2.0;
    const double cell = span / (SIZE - 1);
    const double gx = left + margin;
    const double gy = top + margin;

    drawBoardBackground(canvas, left, top, side, side);

    // 网格
    canvas.save();
    canvas.set_color(ARGB_GRID);
    canvas.set_line_width(std::max(1.0, side * 0.0022));
    canvas.begin_new_path();
    for (int i = 0; i < SIZE; ++i) {
        canvas.move_to(gx + i * cell, gy);
        canvas.line_to(gx + i * cell, gy + span);
        canvas.move_to(gx, gy + i * cell);
        canvas.line_to(gx + span, gy + i * cell);
    }
    canvas.stroke();
    canvas.restore();

    // 星位
    static const int stars[5][2] = { { 3, 3 }, { 11, 3 }, { 3, 11 }, { 11, 11 }, { 7, 7 } };
    canvas.set_color(ARGB_TEXT_DIM);
    for (const auto& s : stars) {
        canvas.begin_new_path();
        canvas.arc(gx + s[0] * cell, gy + s[1] * cell,
            std::max(2.0, cell * 0.10), 0, 2.0 * M_PI);
        canvas.fill();
    }

    // 获胜连线
    if (mWinCells.size() >= 2) {
        const int a = mWinCells.front();
        const int b = mWinCells.back();
        canvas.save();
        canvas.begin_new_path();
        canvas.set_color(ARGB_YELLOW);
        canvas.set_line_width(cell * 0.5);
        canvas.set_line_cap(Cairo::Context::LineCap::ROUND);
        canvas.move_to(gx + (a % SIZE) * cell, gy + (a / SIZE) * cell);
        canvas.line_to(gx + (b % SIZE) * cell, gy + (b / SIZE) * cell);
        canvas.stroke();
        canvas.restore();
    }

    // 棋子
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            const int who = at(r, c);
            if (who == 0) continue;
            const double cx = gx + c * cell;
            const double cy = gy + r * cell;
            const double radius = cell * 0.42;
            canvas.begin_new_path();
            canvas.arc(cx, cy, radius, 0, 2.0 * M_PI);
            canvas.set_color(who == 1 ? ARGB_CYAN : ARGB_PINK);
            canvas.fill_preserve();
            canvas.set_color(who == 1 ? ARGB_BORDER_BRIGHT : ARGB_TEXT);
            canvas.set_line_width(std::max(1.0, side * 0.002));
            canvas.stroke();
            canvas.begin_new_path();
            canvas.arc(cx - radius * 0.30, cy - radius * 0.30, radius * 0.28, 0, 2.0 * M_PI);
            canvas.set_color(0x66FFFFFFu);
            canvas.fill();
        }
    }

    // 最后一手标记
    if (mLastMove >= 0 && mResult == 0) {
        const double cx = gx + (mLastMove % SIZE) * cell;
        const double cy = gy + (mLastMove / SIZE) * cell;
        canvas.begin_new_path();
        canvas.arc(cx, cy, cell * 0.16, 0, 2.0 * M_PI);
        canvas.set_color(ARGB_BUTTON_TEXT);
        canvas.fill();
    }

    if (mResult == 0) {
        const double cx = gx + (mCursor % SIZE) * cell;
        const double cy = gy + (mCursor / SIZE) * cell;
        if (mTouchPending) {
            // 待确认落点：显示半透明预览棋子
            canvas.begin_new_path();
            canvas.arc(cx, cy, cell * 0.38, 0, 2.0 * M_PI);
            canvas.set_color(mCurrentPlayer == 1 ? 0x8839E6FFu : 0x88FF4FA3u);
            canvas.fill();
        }
        drawRoundRect(canvas, cx - cell * 0.5, cy - cell * 0.5, cell, cell, cell * 0.16);
        canvas.set_color(ARGB_YELLOW);
        canvas.set_line_width(std::max(2.0, side * 0.006));
        canvas.stroke();
    } else {
        std::string title;
        if (mResult == 3) title = "DRAW";
        else if (mMode == MODE_AI) title = mResult == 1 ? "YOU WIN" : "AI WINS";
        else title = mResult == 1 ? "X WINS" : "O WINS";
        drawOverlay(canvas, left, top, side, side, title, "点击棋盘 / 回车 重新开始");
    }
}
