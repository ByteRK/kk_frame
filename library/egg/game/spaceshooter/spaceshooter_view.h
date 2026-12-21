/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/spaceshooter/spaceshooter_view.h
 * @Description: 打飞机 / 太空侵略者游戏控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __SPACESHOOTER_VIEW_H__
#define __SPACESHOOTER_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>
#include <vector>

class SpaceShooterView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int score, int lives, int gameOver);

    enum { ALIEN_ROWS = 5, ALIEN_COLS = 8 };

public:
    SpaceShooterView(int w, int h);
    SpaceShooterView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~SpaceShooterView() override;

    void reset();
    void step(int deltaMs);
    void setMoveDir(int dir);
    void fire();

    int  getScore() const { return mScore; }
    int  getLives() const { return mLives; }
    int  getWave() const { return mWave; }
    bool isGameOver() const { return mGameOver; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    struct Bullet { float x; float y; };
    struct Bomb { float x; float y; };

    void notifyState();
    void nextWave();
    void loseLife();

private:
    float mPlayerX{ 260.f };
    float mMoveDir{ 0.f };
    float mFireCooldownMs{ 0.f };
    float mInvulnMs{ 0.f };
    float mBombTimerMs{ 1000.f };
    float mFormationX{ 99.f };
    float mFormationY{ 46.f };
    float mFormationSpeed{ 34.f };
    int   mFormationDir{ 1 };
    bool  mAlive[ALIEN_ROWS * ALIEN_COLS];
    std::vector<Bullet> mBullets;
    std::vector<Bomb>   mBombs;
    int   mScore{ 0 };
    int   mLives{ 3 };
    int   mWave{ 1 };
    bool  mGameOver{ false };
    bool  mDragging{ false };
    bool  mDragMoved{ false };
    float mDownX{ 0.f };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__SPACESHOOTER_VIEW_H__
