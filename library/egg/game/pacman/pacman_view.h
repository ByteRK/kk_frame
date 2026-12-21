/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/pacman/pacman_view.h
 * @Description: 吃豆人游戏控件（吃光豆子，躲避幽灵）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __PACMAN_VIEW_H__
#define __PACMAN_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>

class PacmanView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int score, int lives, int result);  // 0 进行中，1 胜利，2 失败

    enum Direction { DIR_UP = 0, DIR_RIGHT = 1, DIR_DOWN = 2, DIR_LEFT = 3 };
    enum { MAZE_W = 19, MAZE_H = 21, GHOSTS = 4 };

public:
    PacmanView(int w, int h);
    PacmanView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~PacmanView() override;

    void reset();
    void step(int deltaMs);
    void setDir(int dir);

    int  getScore() const { return mScore; }
    int  getLives() const { return mLives; }
    int  getResult() const { return mResult; }
    bool isGameOver() const { return mResult != 0; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    struct Ghost {
        int r{ 0 };
        int c{ 0 };
        int dir{ 0 };
        int spawnR{ 0 };
        int spawnC{ 0 };
        float acc{ 0.f };
    };

    void notifyState();
    bool isWall(int r, int c) const;
    void resetPositions();
    void playerStep();
    void ghostStep(Ghost& g);
    void checkCollisions();

private:
    char  mMap[MAZE_H][MAZE_W];
    Ghost mGhosts[GHOSTS];
    int   mPlayerR{ 19 };
    int   mPlayerC{ 9 };
    int   mPlayerDir{ DIR_LEFT };
    int   mWantDir{ DIR_LEFT };
    float mPlayerAcc{ 0.f };
    float mAnimMs{ 0.f };
    float mFrightMs{ 0.f };
    int   mEatCombo{ 0 };
    int   mPelletsLeft{ 0 };
    int   mScore{ 0 };
    int   mLives{ 3 };
    int   mResult{ 0 };
    bool  mTracking{ false };
    float mDownX{ 0.f };
    float mDownY{ 0.f };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__PACMAN_VIEW_H__
