/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/breakout/breakout_view.cc
 * @Description: 打砖块棋盘控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "breakout_view.h"
#include "egg_style.h"

#include <algorithm>
#include <cmath>

DECLARE_WIDGET(BreakoutView);

namespace {

    const float FIELD = 420.0f;         // 逻辑场地尺寸
    const float PADDLE_W = 74.0f;
    const float PADDLE_H = 10.0f;
    const float PADDLE_Y = FIELD - 22.0f;
    const float BALL_R = 4.0f;
    const float BRICK_LEFT = 14.0f;
    const float BRICK_TOP = 34.0f;
    const float BRICK_GAP = 4.0f;
    const float BRICK_H = 15.0f;

    float brickWidth() {
        return (FIELD - BRICK_LEFT * 2.0f - (BreakoutView::COLS - 1) * BRICK_GAP)
            / BreakoutView::COLS;
    }

} // namespace

BreakoutView::BreakoutView(int w, int h) : View(w, h) {
    reset();
}

BreakoutView::BreakoutView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

BreakoutView::~BreakoutView() { }

void BreakoutView::resetBricks() {
    for (int r = 0; r < ROWS; ++r)
        for (int c = 0; c < COLS; ++c)
            mBricks[r][c] = true;
}

void BreakoutView::resetBall() {
    mBallX = FIELD / 2.0f;
    mBallY = FIELD - 90.0f;
    mVelX = 3.2f;
    mVelY = -3.6f;
}

void BreakoutView::reset() {
    mPaddleX = FIELD / 2.0f;
    mScore = 0;
    mLives = 3;
    mSpeedScale = 1.0f;
    mMoveDir = 0;
    mGameOver = false;
    resetBricks();
    resetBall();
    notifyState();
    invalidate();
}

void BreakoutView::notifyState() {
    if (mOnStateChange) mOnStateChange(mScore, mLives);
}

void BreakoutView::setMoveDir(int dir) {
    mMoveDir = dir < 0 ? -1 : (dir > 0 ? 1 : 0);
}

void BreakoutView::step() {
    if (mGameOver) return;

    // 挡板移动
    mPaddleX += mMoveDir * 7.0f;
    mPaddleX = std::max(PADDLE_W / 2.0f, std::min(FIELD - PADDLE_W / 2.0f, mPaddleX));

    // 小球移动
    mBallX += mVelX * mSpeedScale;
    mBallY += mVelY * mSpeedScale;

    if (mBallX - BALL_R < 0) {
        mBallX = BALL_R;
        mVelX = std::fabs(mVelX);
    } else if (mBallX + BALL_R > FIELD) {
        mBallX = FIELD - BALL_R;
        mVelX = -std::fabs(mVelX);
    }
    if (mBallY - BALL_R < 0) {
        mBallY = BALL_R;
        mVelY = std::fabs(mVelY);
    }

    // 挡板反弹
    if (mVelY > 0 && mBallY + BALL_R >= PADDLE_Y && mBallY - BALL_R <= PADDLE_Y + PADDLE_H
        && mBallX >= mPaddleX - PADDLE_W / 2.0f - BALL_R
        && mBallX <= mPaddleX + PADDLE_W / 2.0f + BALL_R) {
        mBallY = PADDLE_Y - BALL_R;
        mVelY = -std::fabs(mVelY);
        const float offset = (mBallX - mPaddleX) / (PADDLE_W / 2.0f);
        mVelX = offset * 4.2f;
        if (std::fabs(mVelX) < 1.2f) mVelX = mVelX >= 0 ? 1.2f : -1.2f;
    }

    // 掉落底部
    if (mBallY - BALL_R > FIELD) {
        --mLives;
        if (mLives <= 0) {
            mLives = 0;
            mGameOver = true;
        } else {
            resetBall();
        }
        notifyState();
        invalidate();
        return;
    }

    // 砖块碰撞
    const float bw = brickWidth();
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            if (!mBricks[r][c]) continue;
            const float bx = BRICK_LEFT + c * (bw + BRICK_GAP);
            const float by = BRICK_TOP + r * (BRICK_H + BRICK_GAP);
            if (mBallX + BALL_R > bx && mBallX - BALL_R < bx + bw
                && mBallY + BALL_R > by && mBallY - BALL_R < by + BRICK_H) {
                mBricks[r][c] = false;
                mScore += 10;

                const float overlapX = std::min(mBallX + BALL_R - bx, bx + bw - (mBallX - BALL_R));
                const float overlapY = std::min(mBallY + BALL_R - by, by + BRICK_H - (mBallY - BALL_R));
                if (overlapX < overlapY) mVelX = -mVelX;
                else mVelY = -mVelY;

                bool remain = false;
                for (int rr = 0; rr < ROWS && !remain; ++rr)
                    for (int cc = 0; cc < COLS; ++cc)
                        if (mBricks[rr][cc]) {
                            remain = true;
                            break;
                        }
                if (!remain) {
                    // 清屏后重新铺砖并提速
                    resetBricks();
                    mSpeedScale = std::min(1.8f, mSpeedScale + 0.15f);
                    resetBall();
                }
                notifyState();
                invalidate();
                return;
            }
        }
    }

    invalidate();
}

bool BreakoutView::onTouchEvent(cdroid::MotionEvent& evt) {
    const int action = evt.getAction();
    if (mGameOver) {
        if (action == cdroid::MotionEvent::ACTION_UP) reset();
        return true;
    }
    if (action == cdroid::MotionEvent::ACTION_DOWN
        || action == cdroid::MotionEvent::ACTION_MOVE) {
        const float side = std::min(getWidth(), getHeight());
        if (side > 0) {
            const float left = (getWidth() - side) / 2.0f;
            float x = (evt.getX() - left) / side * FIELD;
            x = std::max(PADDLE_W / 2.0f, std::min(FIELD - PADDLE_W / 2.0f, x));
            mPaddleX = x;
            invalidate();
        }
    }
    return true;
}

void BreakoutView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return;

    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double scale = side / FIELD;

    drawBoardBackground(canvas, left, top, side, side);

    static const uint32_t rowColors[ROWS] = {
        ARGB_PINK, ARGB_YELLOW, ARGB_CYAN, ARGB_GREEN, ARGB_PURPLE
    };
    const float bw = brickWidth();
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            if (!mBricks[r][c]) continue;
            const double bx = left + (BRICK_LEFT + c * (bw + BRICK_GAP)) * scale;
            const double by = top + (BRICK_TOP + r * (BRICK_H + BRICK_GAP)) * scale;
            drawRoundRect(canvas, bx, by, bw * scale, BRICK_H * scale, 3.0 * scale);
            canvas.set_color(rowColors[r]);
            canvas.fill();
        }
    }

    const double paddleX = left + (mPaddleX - PADDLE_W / 2.0f) * scale;
    const double paddleY = top + PADDLE_Y * scale;
    drawRoundRect(canvas, paddleX, paddleY, PADDLE_W * scale, PADDLE_H * scale, PADDLE_H * scale * 0.5);
    canvas.set_color(ARGB_CYAN);
    canvas.fill();

    canvas.set_color(ARGB_YELLOW);
    canvas.begin_new_path();
    canvas.arc(left + mBallX * scale, top + mBallY * scale, BALL_R * scale, 0, 2.0 * M_PI);
    canvas.fill();

    if (mGameOver) {
        drawOverlay(canvas, left, top, side, side, "GAME OVER", "点击棋盘 / 回车 重新开始");
    }
}
