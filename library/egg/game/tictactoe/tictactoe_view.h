/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/tictactoe/tictactoe_view.h
 * @Description: 井字棋棋盘控件（人机 / 双人对战）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __TICTACTOE_VIEW_H__
#define __TICTACTOE_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>

class TicTacToeView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int result);  // 0 进行中，1 X 胜，2 O 胜，3 平局

    enum Mode { MODE_AI = 0, MODE_PVP = 1 };
    enum { SIZE = 3 };

public:
    TicTacToeView(int w, int h);
    TicTacToeView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~TicTacToeView() override;

    void reset();
    void setMode(int mode);
    int  getMode() const { return mMode; }
    int  getCurrentPlayer() const { return mCurrentPlayer; }
    void moveCursor(int dx, int dy);
    void confirm();
    int  getResult() const { return mResult; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    bool lineWins(int who) const;
    bool boardFull() const;
    void aiMove();
    void place(int index);
    void notifyState();

private:
    int  mBoard[SIZE * SIZE];
    int  mCursor{ 4 };
    int  mResult{ 0 };
    int  mMode{ MODE_AI };
    int  mCurrentPlayer{ 1 };
    bool mTouchPending{ false };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__TICTACTOE_VIEW_H__
