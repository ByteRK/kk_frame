/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/memory/memory_view.h
 * @Description: 记忆翻牌棋盘控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __MEMORY_VIEW_H__
#define __MEMORY_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>

class MemoryView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int moves, int matched);
    enum { COLS = 4, ROWS = 4 };

public:
    MemoryView(int w, int h);
    MemoryView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~MemoryView() override;

    void reset();
    void step(int deltaMs);
    void moveCursor(int dx, int dy);
    void confirm();

    int  getMoves() const { return mMoves; }
    int  getMatchedPairs() const { return mMatchedPairs; }
    bool isGameOver() const { return mGameOver; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    void flip(int index);
    void notifyState();

private:
    int  mCards[COLS * ROWS];
    bool mRevealed[COLS * ROWS];
    bool mMatched[COLS * ROWS];
    int  mCursor{ 0 };
    int  mFirst{ -1 };
    int  mSecond{ -1 };
    int  mMismatchMs{ 0 };
    int  mMoves{ 0 };
    int  mMatchedPairs{ 0 };
    bool mGameOver{ false };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__MEMORY_VIEW_H__
