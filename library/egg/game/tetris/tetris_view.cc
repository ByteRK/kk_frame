/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/tetris/tetris_view.cc
 * @Description: 俄罗斯方块棋盘控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "tetris_view.h"
#include "egg_style.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <random>

DECLARE_WIDGET(TetrisView);

namespace {

    const int kShapes[7][4][4] = {
        // I
        { { 0, 0, 0, 0 }, { 1, 1, 1, 1 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
        // O
        { { 1, 1, 0, 0 }, { 1, 1, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
        // T
        { { 0, 1, 0, 0 }, { 1, 1, 1, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
        // S
        { { 0, 1, 1, 0 }, { 1, 1, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
        // Z
        { { 1, 1, 0, 0 }, { 0, 1, 1, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
        // J
        { { 1, 0, 0, 0 }, { 1, 1, 1, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
        // L
        { { 0, 0, 1, 0 }, { 1, 1, 1, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    };

    const uint32_t kColors[7] = {
        egg::style::ARGB_CYAN, egg::style::ARGB_YELLOW, egg::style::ARGB_PURPLE,
        egg::style::ARGB_GREEN, egg::style::ARGB_PINK, egg::style::ARGB_BLUE,
        egg::style::ARGB_ORANGE,
    };

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

} // namespace

TetrisView::TetrisView(int w, int h) : View(w, h) {
    reset();
}

TetrisView::TetrisView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

TetrisView::~TetrisView() { }

void TetrisView::reset() {
    memset(mGrid, 0, sizeof(mGrid));
    memset(mPiece, 0, sizeof(mPiece));
    mPieceX = 3;
    mPieceY = 0;
    mColorIdx = 1;
    mScore = 0;
    mLines = 0;
    mGameOver = false;
    spawnPiece();
    notifyState();
    invalidate();
}

void TetrisView::notifyState() {
    if (mOnStateChange) mOnStateChange(mScore, mLines);
}

bool TetrisView::collide(const int shape[4][4], int x, int y) const {
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (!shape[r][c]) continue;
            const int gx = x + c;
            const int gy = y + r;
            if (gx < 0 || gx >= COLS || gy >= ROWS) return true;
            if (gy >= 0 && mGrid[gy][gx] != 0) return true;
        }
    }
    return false;
}

void TetrisView::spawnPiece() {
    const int index = static_cast<int>(randomEngine()() % 7);
    memcpy(mPiece, kShapes[index], sizeof(mPiece));
    mColorIdx = index + 1;
    mPieceX = 3;
    mPieceY = 0;
    if (collide(mPiece, mPieceX, mPieceY)) {
        mGameOver = true;
    }
}

void TetrisView::moveLeft() {
    if (mGameOver) return;
    if (!collide(mPiece, mPieceX - 1, mPieceY)) {
        --mPieceX;
        invalidate();
    }
}

void TetrisView::moveRight() {
    if (mGameOver) return;
    if (!collide(mPiece, mPieceX + 1, mPieceY)) {
        ++mPieceX;
        invalidate();
    }
}

void TetrisView::rotate() {
    if (mGameOver) return;

    int rotated[4][4] = { { 0 } };
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            if (mPiece[r][c]) rotated[c][3 - r] = mPiece[r][c];

    const int offsets[3] = { 0, -1, 1 };
    for (int i = 0; i < 3; ++i) {
        const int nx = mPieceX + offsets[i];
        if (!collide(rotated, nx, mPieceY)) {
            memcpy(mPiece, rotated, sizeof(mPiece));
            mPieceX = nx;
            invalidate();
            return;
        }
    }
}

void TetrisView::clearLines() {
    int cleared = 0;
    for (int r = ROWS - 1; r >= 0; --r) {
        bool full = true;
        for (int c = 0; c < COLS; ++c) {
            if (mGrid[r][c] == 0) {
                full = false;
                break;
            }
        }
        if (!full) continue;

        ++cleared;
        for (int rr = r; rr > 0; --rr)
            for (int c = 0; c < COLS; ++c)
                mGrid[rr][c] = mGrid[rr - 1][c];
        for (int c = 0; c < COLS; ++c)
            mGrid[0][c] = 0;
        ++r;    // 重新检查当前行
    }
    if (cleared > 0) {
        mLines += cleared;
        mScore += cleared * 100;
    }
}

void TetrisView::lockPiece() {
    bool aboveTop = false;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (!mPiece[r][c]) continue;
            const int gx = mPieceX + c;
            const int gy = mPieceY + r;
            if (gy < 0) {
                aboveTop = true;
            } else if (gy < ROWS && gx >= 0 && gx < COLS) {
                mGrid[gy][gx] = mColorIdx;
            }
        }
    }

    clearLines();
    if (aboveTop) mGameOver = true;
    else spawnPiece();
    notifyState();
    invalidate();
}

void TetrisView::step() {
    if (mGameOver) return;
    if (!collide(mPiece, mPieceX, mPieceY + 1)) {
        ++mPieceY;
        invalidate();
    } else {
        lockPiece();
    }
}

void TetrisView::softDrop() {
    step();
}

bool TetrisView::onTouchEvent(cdroid::MotionEvent& evt) {
    switch (evt.getActionMasked()) {
    case cdroid::MotionEvent::ACTION_DOWN:
        mDownX = evt.getX();
        mDownY = evt.getY();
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
        const float side = static_cast<float>(std::min(getWidth(), getHeight()));
        const float threshold = std::max(24.f, side * 0.08f);
        const float stepUnit = std::max(24.f, side * 0.12f);
        if (std::fabs(dx) < threshold && std::fabs(dy) < threshold) {
            // 轻点棋盘旋转方块
            rotate();
        } else if (std::fabs(dx) > std::fabs(dy)) {
            // 水平滑动按距离移动多格
            const int steps = std::min(static_cast<int>(COLS), std::max(1, static_cast<int>(std::fabs(dx) / stepUnit)));
            for (int i = 0; i < steps; ++i) {
                if (dx > 0) moveRight();
                else moveLeft();
            }
        } else if (dy < 0) {
            // 上滑旋转
            rotate();
        } else {
            // 下滑软降，按距离下落多格
            const int steps = std::min(static_cast<int>(ROWS), std::max(1, static_cast<int>(std::fabs(dy) / stepUnit)));
            for (int i = 0; i < steps; ++i) softDrop();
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

void TetrisView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const double width = getWidth();
    const double height = getHeight();
    if (width <= 0 || height <= 0) return;

    const double margin = std::min(width, height) * 0.04;
    const double cell = std::min((width - margin * 2.0) / COLS,
        (height - margin * 2.0) / ROWS);
    if (cell <= 0) return;

    const double gridW = cell * COLS;
    const double gridH = cell * ROWS;
    const double boardW = gridW + margin * 2.0;
    const double boardH = gridH + margin * 2.0;
    const double boardX = (width - boardW) / 2.0;
    const double boardY = (height - boardH) / 2.0;
    const double gridX = boardX + margin;
    const double gridY = boardY + margin;
    drawBoardBackground(canvas, boardX, boardY, boardW, boardH);

    canvas.set_color(ARGB_GRID_LINE);
    canvas.set_line_width(1);
    canvas.begin_new_path();
    for (int c = 0; c <= COLS; ++c) {
        canvas.move_to(gridX + c * cell, gridY);
        canvas.line_to(gridX + c * cell, gridY + gridH);
    }
    for (int r = 0; r <= ROWS; ++r) {
        canvas.move_to(gridX, gridY + r * cell);
        canvas.line_to(gridX + gridW, gridY + r * cell);
    }
    canvas.stroke();

    auto drawBlock = [&](int x, int y, int colorIndex, double inset) {
        if (colorIndex <= 0 || colorIndex > 7) return;
        drawRoundRect(canvas, gridX + x * cell + inset, gridY + y * cell + inset,
            cell - inset * 2.0, cell - inset * 2.0, cell * 0.15);
        canvas.set_color(kColors[colorIndex - 1]);
        canvas.fill();
    };

    const double inset = cell * 0.08;
    for (int r = 0; r < ROWS; ++r)
        for (int c = 0; c < COLS; ++c)
            if (mGrid[r][c] > 0) drawBlock(c, r, mGrid[r][c], inset);

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            if (!mPiece[r][c]) continue;
            const int gy = mPieceY + r;
            const int gx = mPieceX + c;
            if (gy >= 0 && gy < ROWS && gx >= 0 && gx < COLS) drawBlock(gx, gy, mColorIdx, inset);
        }
    }

    if (mGameOver) {
        drawOverlay(canvas, boardX, boardY, boardW, boardH, "GAME OVER", "点击棋盘 / 回车 重新开始");
    }
}
