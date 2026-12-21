/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/slider/slider_view.h
 * @Description: 数字华容道棋盘控件（4x4 滑块拼图）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __SLIDER_VIEW_H__
#define __SLIDER_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>

class SliderView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int moves, int solved);

    enum { SIZE = 4 };

public:
    SliderView(int w, int h);
    SliderView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~SliderView() override;

    void reset();
    bool moveDirection(int dx, int dy);  // 方块移动方向，如 (0,-1) 表示方块上移
    bool moveTile(int index);            // 点击某个与空格相邻的方块
    int  getMoves() const { return mMoves; }
    bool isSolved() const { return mSolved; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    void notifyState();
    void swapWithBlank(int index);
    int  cellAt(float x, float y) const;

private:
    int  mTiles[SIZE * SIZE];
    int  mBlank{ SIZE * SIZE - 1 };
    int  mMoves{ 0 };
    bool mSolved{ false };
    float mDownX{ 0.f };
    float mDownY{ 0.f };
    bool  mTracking{ false };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__SLIDER_VIEW_H__
