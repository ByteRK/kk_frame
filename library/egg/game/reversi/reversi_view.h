/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/reversi/reversi_view.h
 * @Description: 翻转棋棋盘控件（人机 / 双人对战）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __REVERSI_VIEW_H__
#define __REVERSI_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>

class ReversiView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int result);  // 0 进行中，1 X 胜，2 O 胜，3 平局

    enum Mode { MODE_AI = 0, MODE_PVP = 1 };
    enum { SIZE = 8 };

public:
    ReversiView(int w, int h);
    ReversiView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~ReversiView() override;

    void reset();
    void setMode(int mode);
    int  getMode() const { return mMode; }
    int  getCurrentPlayer() const { return mCurrentPlayer; }
    int  getResult() const { return mResult; }
    int  getScore1() const;
    int  getScore2() const;
    bool wasPassed() const { return mPassed; }
    void moveCursor(int dx, int dy);
    void confirm();
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    bool canPlace(int r, int c, int who) const;
    bool hasAnyMove(int who) const;
    void applyMove(int r, int c, int who);
    void place(int r, int c);
    void advanceTurn();
    void aiMove();
    void finishByCount();
    void notifyState();

private:
    int  mBoard[SIZE * SIZE];
    int  mCursor{ 3 * SIZE + 2 };
    int  mLastMove{ -1 };
    int  mResult{ 0 };
    int  mMode{ MODE_AI };
    int  mCurrentPlayer{ 1 };
    bool mPassed{ false };
    bool mTouchPending{ false };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__REVERSI_VIEW_H__
