/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/match3/match3_view.cc
 * @Description: 三消棋盘控件（交换相邻宝石，三连消除）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "match3_view.h"
#include "egg_style.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <random>

DECLARE_WIDGET(Match3View);

namespace {

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

    int randKind() {
        std::uniform_int_distribution<int> dist(0, Match3View::KINDS - 1);
        return dist(randomEngine());
    }

    bool adjacent(int a, int b) {
        const int r1 = a / Match3View::SIZE, c1 = a % Match3View::SIZE;
        const int r2 = b / Match3View::SIZE, c2 = b % Match3View::SIZE;
        return std::abs(r1 - r2) + std::abs(c1 - c2) == 1;
    }

} // namespace

Match3View::Match3View(int w, int h) : View(w, h) {
    reset();
}

Match3View::Match3View(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

Match3View::~Match3View() { }

void Match3View::notifyState() {
    if (mOnStateChange) mOnStateChange(mScore, mTimeLeft, mGameOver ? 1 : 0);
}

bool Match3View::hasMatchIn(const int* board) const {
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c + 2 < SIZE; ++c) {
            const int v = board[r * SIZE + c];
            if (v >= 0 && v == board[r * SIZE + c + 1] && v == board[r * SIZE + c + 2])
                return true;
        }
    }
    for (int c = 0; c < SIZE; ++c) {
        for (int r = 0; r + 2 < SIZE; ++r) {
            const int v = board[r * SIZE + c];
            if (v >= 0 && v == board[(r + 1) * SIZE + c] && v == board[(r + 2) * SIZE + c])
                return true;
        }
    }
    return false;
}

bool Match3View::hasPossibleMove() {
    int tmp[SIZE * SIZE];
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            if (c + 1 < SIZE) {
                memcpy(tmp, mBoard, sizeof(tmp));
                std::swap(tmp[r * SIZE + c], tmp[r * SIZE + c + 1]);
                if (hasMatchIn(tmp)) return true;
            }
            if (r + 1 < SIZE) {
                memcpy(tmp, mBoard, sizeof(tmp));
                std::swap(tmp[r * SIZE + c], tmp[(r + 1) * SIZE + c]);
                if (hasMatchIn(tmp)) return true;
            }
        }
    }
    return false;
}

void Match3View::shuffleBoard() {
    int order[SIZE * SIZE];
    for (int i = 0; i < SIZE * SIZE; ++i) order[i] = i;
    for (int attempt = 0; attempt < 100; ++attempt) {
        std::shuffle(order, order + SIZE * SIZE, randomEngine());
        int tmp[SIZE * SIZE];
        for (int i = 0; i < SIZE * SIZE; ++i) tmp[i] = mBoard[order[i]];
        if (hasMatchIn(tmp)) continue;
        memcpy(mBoard, tmp, sizeof(tmp));
        if (hasPossibleMove()) return;
    }
    // 极端情况兜底：直接重新生成
    fillBoard();
}

void Match3View::fillBoard() {
    for (int attempt = 0; attempt < 100; ++attempt) {
        for (int r = 0; r < SIZE; ++r) {
            for (int c = 0; c < SIZE; ++c) {
                int v = randKind();
                for (int tries = 0; tries < 32; ++tries) {
                    const bool h = (c >= 2 && mBoard[r * SIZE + c - 1] == v
                        && mBoard[r * SIZE + c - 2] == v);
                    const bool vert = (r >= 2 && mBoard[(r - 1) * SIZE + c] == v
                        && mBoard[(r - 2) * SIZE + c] == v);
                    if (!h && !vert) break;
                    v = randKind();
                }
                mBoard[r * SIZE + c] = v;
            }
        }
        if (!hasMatchIn(mBoard) && hasPossibleMove()) return;
    }
}

void Match3View::resolveBoard() {
    int chain = 0;
    while (true) {
        bool matched[SIZE * SIZE];
        memset(matched, 0, sizeof(matched));
        bool any = false;

        for (int r = 0; r < SIZE; ++r) {
            int c = 0;
            while (c < SIZE) {
                const int v = mBoard[r * SIZE + c];
                int end = c + 1;
                while (end < SIZE && mBoard[r * SIZE + end] == v) ++end;
                if (v >= 0 && end - c >= 3) {
                    for (int k = c; k < end; ++k) matched[r * SIZE + k] = true;
                    any = true;
                }
                c = end;
            }
        }
        for (int c = 0; c < SIZE; ++c) {
            int r = 0;
            while (r < SIZE) {
                const int v = mBoard[r * SIZE + c];
                int end = r + 1;
                while (end < SIZE && mBoard[end * SIZE + c] == v) ++end;
                if (v >= 0 && end - r >= 3) {
                    for (int k = r; k < end; ++k) matched[k * SIZE + c] = true;
                    any = true;
                }
                r = end;
            }
        }
        if (!any) break;

        ++chain;
        int removed = 0;
        for (int i = 0; i < SIZE * SIZE; ++i) {
            if (matched[i]) {
                mBoard[i] = -1;
                ++removed;
            }
        }
        mScore += removed * 10 * chain;

        for (int c = 0; c < SIZE; ++c) {
            int keep[SIZE];
            int n = 0;
            for (int r = SIZE - 1; r >= 0; --r) {
                if (mBoard[r * SIZE + c] >= 0) keep[n++] = mBoard[r * SIZE + c];
            }
            int idx = 0;
            for (int r = SIZE - 1; r >= 0; --r) {
                mBoard[r * SIZE + c] = (idx < n) ? keep[idx++] : randKind();
            }
        }
    }
    if (!hasPossibleMove()) shuffleBoard();
}

bool Match3View::trySwap(int a, int b) {
    if (a < 0 || b < 0 || a >= SIZE * SIZE || b >= SIZE * SIZE) return false;
    if (!adjacent(a, b)) return false;
    std::swap(mBoard[a], mBoard[b]);
    if (!hasMatch()) {
        std::swap(mBoard[a], mBoard[b]);
        return false;
    }
    resolveBoard();
    notifyState();
    invalidate();
    return true;
}

void Match3View::reset() {
    mCursor = 0;
    mSelected = -1;
    mScore = 0;
    mTimeLeft = GAME_SECONDS;
    mGameOver = false;
    mTracking = false;
    mDownCell = -1;
    fillBoard();
    notifyState();
    invalidate();
}

void Match3View::tickSecond() {
    if (mGameOver) return;
    --mTimeLeft;
    if (mTimeLeft <= 0) {
        mTimeLeft = 0;
        mGameOver = true;
    }
    notifyState();
    invalidate();
}

void Match3View::moveCursor(int dx, int dy) {
    if (mGameOver) return;
    int row = mCursor / SIZE;
    int col = mCursor % SIZE;
    row = std::max(0, std::min(SIZE - 1, row + dy));
    col = std::max(0, std::min(SIZE - 1, col + dx));
    mCursor = row * SIZE + col;
    invalidate();
}

void Match3View::selectCell(int cell) {
    if (mGameOver || cell < 0 || cell >= SIZE * SIZE) return;
    if (mSelected < 0) {
        mSelected = cell;
    } else if (mSelected == cell) {
        mSelected = -1;
    } else if (adjacent(mSelected, cell)) {
        const int a = mSelected;
        mSelected = -1;
        trySwap(a, cell);
    } else {
        mSelected = cell;
    }
    invalidate();
}

void Match3View::confirm() {
    if (mGameOver) return;
    selectCell(mCursor);
}

int Match3View::cellAt(float x, float y) const {
    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return -1;
    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.03;
    const double cell = (side - margin * 2.0) / SIZE;
    const double x0 = x - (left + margin);
    const double y0 = y - (top + margin);
    if (x0 < 0 || y0 < 0 || x0 >= cell * SIZE || y0 >= cell * SIZE) return -1;
    return static_cast<int>(y0 / cell) * SIZE + static_cast<int>(x0 / cell);
}

bool Match3View::onTouchEvent(cdroid::MotionEvent& evt) {
    switch (evt.getAction()) {
    case cdroid::MotionEvent::ACTION_DOWN:
        mDownX = evt.getX();
        mDownY = evt.getY();
        mDownCell = cellAt(mDownX, mDownY);
        mTracking = true;
        return true;
    case cdroid::MotionEvent::ACTION_UP: {
        if (!mTracking) return true;
        mTracking = false;
        if (mGameOver) {
            reset();
            return true;
        }
        const float dx = evt.getX() - mDownX;
        const float dy = evt.getY() - mDownY;
        const float threshold = std::max(20.f, std::min(getWidth(), getHeight()) * 0.05f);
        if (mDownCell >= 0 && (std::fabs(dx) > threshold || std::fabs(dy) > threshold)) {
            int target = mDownCell;
            if (std::fabs(dx) > std::fabs(dy)) {
                target += dx > 0 ? 1 : -1;
                if (dx < 0 && mDownCell % SIZE == 0) target = -1;
                if (dx > 0 && mDownCell % SIZE == SIZE - 1) target = -1;
            } else {
                target += (dy > 0 ? SIZE : -SIZE);
                if (target < 0 || target >= SIZE * SIZE) target = -1;
            }
            if (target >= 0) {
                mCursor = target;
                mSelected = -1;
                trySwap(mDownCell, target);
            }
        } else {
            const int cell = cellAt(evt.getX(), evt.getY());
            if (cell >= 0) {
                mCursor = cell;
                selectCell(cell);
            }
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

void Match3View::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return;
    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.03;
    const double cell = (side - margin * 2.0) / SIZE;
    const double gx = left + margin;
    const double gy = top + margin;

    static const uint32_t kColors[KINDS] = {
        ARGB_CYAN, ARGB_PINK, ARGB_YELLOW, ARGB_GREEN, ARGB_ORANGE, ARGB_PURPLE,
    };

    drawBoardBackground(canvas, left, top, side, side);

    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            const double x = gx + c * cell + cell * 0.07;
            const double y = gy + r * cell + cell * 0.07;
            const double size = cell * 0.86;
            drawRoundRect(canvas, x, y, size, size, cell * 0.22);
            canvas.set_color(kColors[mBoard[r * SIZE + c] % KINDS]);
            canvas.fill_preserve();
            canvas.set_color(ARGB_BUTTON_TEXT);
            canvas.set_line_width(std::max(1.0, side * 0.0018));
            canvas.stroke();
        }
    }

    if (!mGameOver) {
        if (mSelected >= 0) {
            const int r = mSelected / SIZE, c = mSelected % SIZE;
            drawRoundRect(canvas, gx + c * cell + cell * 0.06, gy + r * cell + cell * 0.06,
                cell * 0.88, cell * 0.88, cell * 0.22);
            canvas.set_color(ARGB_TEXT);
            canvas.set_line_width(std::max(2.0, cell * 0.07));
            canvas.stroke();
        }
        const int r = mCursor / SIZE, c = mCursor % SIZE;
        drawRoundRect(canvas, gx + c * cell + cell * 0.03, gy + r * cell + cell * 0.03,
            cell * 0.94, cell * 0.94, cell * 0.22);
        canvas.set_color(ARGB_YELLOW);
        canvas.set_line_width(std::max(2.0, cell * 0.07));
        canvas.stroke();
    } else {
        drawOverlay(canvas, left, top, side, side, "TIME UP", "点击棋盘 / 回车 重新开始");
    }
}
