/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/frogger/frogger_view.h
 * @Description: 青蛙过河游戏控件（穿过马路与河流到达 3 个家）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __FROGGER_VIEW_H__
#define __FROGGER_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>
#include <vector>

class FroggerView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int score, int lives, int homes, int result);

    enum { COLS = 15, ROWS = 15 };

public:
    FroggerView(int w, int h);
    FroggerView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~FroggerView() override;

    void reset();
    void step(int deltaMs);
    void move(int dx, int dy);

    int  getScore() const { return mScore; }
    int  getLives() const { return mLives; }
    int  getHomes() const { return mHomes; }
    int  getResult() const { return mResult; }
    bool isGameOver() const { return mResult != 0; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    struct Mover {
        float x{ 0.f };
        float w{ 0.f };
        float speed{ 0.f };
    };

    void buildLanes();
    void respawn();
    void loseLife();
    void landHome();
    void notifyState();

private:
    std::vector<Mover> mCars[5];
    std::vector<Mover> mLogs[5];
    bool mHomesFilled[3];
    int   mRow{ 13 };
    float mX{ 210.f };
    int   mScore{ 0 };
    int   mLives{ 3 };
    int   mHomes{ 0 };
    int   mResult{ 0 };       // 0 进行中，1 全部到家，2 游戏结束
    bool  mTracking{ false };
    float mDownX{ 0.f };
    float mDownY{ 0.f };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__FROGGER_VIEW_H__
