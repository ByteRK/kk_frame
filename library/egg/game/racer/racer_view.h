/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/racer/racer_view.h
 * @Description: 赛车躲避游戏控件（三车道切换躲避车辆）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __RACER_VIEW_H__
#define __RACER_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>
#include <vector>

class RacerView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int score, int gameOver);

    enum { LANES = 3 };

public:
    RacerView(int w, int h);
    RacerView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~RacerView() override;

    void reset();
    void step(int deltaMs);
    void changeLane(int delta);

    int  getScore() const { return mScore; }
    bool isGameOver() const { return mGameOver; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    struct Obstacle {
        int   lane{ 0 };
        float y{ 0.f };
        int   color{ 0 };
    };

    void spawn();
    void notifyState();

private:
    float mPlayerX{ 160.f };
    int   mTargetLane{ 1 };
    float mDistance{ 0.f };
    float mSpawnMs{ 900.f };
    int   mScore{ 0 };
    bool  mGameOver{ false };
    bool  mTracking{ false };
    float mDownX{ 0.f };
    float mDownY{ 0.f };
    std::vector<Obstacle> mObstacles;
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__RACER_VIEW_H__
