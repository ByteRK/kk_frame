/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/dino/dino_view.h
 * @Description: 恐龙快跑游戏控件（跳跃躲避仙人掌）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __DINO_VIEW_H__
#define __DINO_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>
#include <vector>

class DinoView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int score, int gameOver);

public:
    DinoView(int w, int h);
    DinoView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~DinoView() override;

    void reset();
    void step(int deltaMs);
    void jump();

    int  getScore() const { return mScore; }
    bool isGameOver() const { return mGameOver; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    struct Obstacle {
        float x{ 0.f };
        float w{ 0.f };
        float h{ 0.f };
    };

    void notifyState();

private:
    std::vector<Obstacle> mObstacles;
    float mDinoY{ 0.f };        // 离地高度
    float mVelY{ 0.f };         // 向上速度
    bool  mOnGround{ true };
    float mDistance{ 0.f };
    float mSpawnMs{ 1300.f };
    int   mScore{ 0 };
    bool  mGameOver{ false };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__DINO_VIEW_H__
