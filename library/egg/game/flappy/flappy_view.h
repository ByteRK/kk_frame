/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/flappy/flappy_view.h
 * @Description: 像素小鸟游戏控件（点击拍翅穿越水管）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __FLAPPY_VIEW_H__
#define __FLAPPY_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>
#include <vector>

class FlappyView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int score, int state);

    enum State { STATE_READY = 0, STATE_PLAYING = 1, STATE_OVER = 2 };

public:
    FlappyView(int w, int h);
    FlappyView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~FlappyView() override;

    void reset();
    void flap();
    void step(int deltaMs);

    int  getScore() const { return mScore; }
    int  getState() const { return mState; }
    bool isGameOver() const { return mState == STATE_OVER; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    struct Pipe {
        float x{ 0.f };
        float gapCenter{ 0.f };
        bool  scored{ false };
    };

    float worldWidth() const;
    void spawnPipe(float x);
    bool hitPipe(const Pipe& pipe) const;
    void finish();
    void notifyState();

private:
    std::vector<Pipe> mPipes;
    int   mScore{ 0 };
    int   mState{ STATE_READY };
    float mBirdY{ 45.f };       // 以 100 为世界高度单位
    float mBirdVy{ 0.f };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__FLAPPY_VIEW_H__
