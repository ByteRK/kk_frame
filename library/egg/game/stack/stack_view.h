/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/stack/stack_view.h
 * @Description: 叠方块游戏控件（看准时机落下方块叠高塔）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __STACK_VIEW_H__
#define __STACK_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>
#include <vector>

class StackView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int score, int gameOver);

public:
    StackView(int w, int h);
    StackView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~StackView() override;

    void reset();
    void step(int deltaMs);
    void dropBlock();

    int  getScore() const { return mScore; }
    bool isGameOver() const { return mGameOver; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    struct Block {
        float x{ 0.f };
        float y{ 0.f };
        float w{ 0.f };
        int   color{ 0 };
    };

    void spawnMoving();
    void notifyState();

private:
    std::vector<Block> mBlocks;
    float mMovingX{ 0.f };
    float mMovingY{ 0.f };
    float mMovingW{ 0.f };
    float mMovingDir{ 1.f };
    int   mMovingColor{ 1 };
    float mScroll{ 0.f };
    int   mScore{ 0 };
    bool  mGameOver{ false };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__STACK_VIEW_H__
