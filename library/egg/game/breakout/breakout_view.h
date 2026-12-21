/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/breakout/breakout_view.h
 * @Description: 打砖块棋盘控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __BREAKOUT_VIEW_H__
#define __BREAKOUT_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>

class BreakoutView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int score, int lives);

    enum { COLS = 8, ROWS = 5 };

public:
    BreakoutView(int w, int h);
    BreakoutView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~BreakoutView() override;

    void reset();
    void step();
    void setMoveDir(int dir);

    int  getScore() const { return mScore; }
    int  getLives() const { return mLives; }
    bool isGameOver() const { return mGameOver; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    void resetBall();
    void resetBricks();
    void notifyState();

private:
    float mPaddleX{ 210.0f };
    float mBallX{ 210.0f };
    float mBallY{ 330.0f };
    float mVelX{ 3.2f };
    float mVelY{ -3.6f };
    float mSpeedScale{ 1.0f };
    int   mScore{ 0 };
    int   mLives{ 3 };
    int   mMoveDir{ 0 };
    bool  mGameOver{ false };
    bool  mBricks[ROWS][COLS];
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__BREAKOUT_VIEW_H__
