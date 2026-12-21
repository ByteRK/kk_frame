/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/whack/whack_view.h
 * @Description: 打地鼠棋盘控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __WHACK_VIEW_H__
#define __WHACK_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>

class WhackView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int score, int seconds);
    enum { SIZE = 3 };

public:
    WhackView(int w, int h);
    WhackView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~WhackView() override;

    void reset();
    void step();
    void moveCursor(int dx, int dy);
    void hit();

    int  getScore() const { return mScore; }
    int  getTimeLeft() const { return mTimeLeft; }
    bool isGameOver() const { return mGameOver; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    void notifyState();

private:
    int  mMoles[SIZE * SIZE];
    int  mCursor{ 4 };
    int  mScore{ 0 };
    int  mTicksLeft{ 60 };      // 500ms 一跳，共 30 秒
    int  mTimeLeft{ 30 };
    bool mGameOver{ false };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__WHACK_VIEW_H__
