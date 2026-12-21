/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/connect4/connect4_view.h
 * @Description: 四子棋棋盘控件（重力落子，人机 / 双人对战）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __CONNECT4_VIEW_H__
#define __CONNECT4_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>

class Connect4View : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int result);  // 0 进行中，1 X 胜，2 O 胜，3 平局

    enum Mode { MODE_AI = 0, MODE_PVP = 1 };
    enum { COLS = 7, ROWS = 6 };

public:
    Connect4View(int w, int h);
    Connect4View(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~Connect4View() override;

    void reset();
    void setMode(int mode);
    int  getMode() const { return mMode; }
    int  getCurrentPlayer() const { return mCurrentPlayer; }
    int  getResult() const { return mResult; }
    int  getCursorCol() const { return mCursor; }
    void moveCursor(int dx);
    void confirm();
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    bool boardFull() const;
    int  dropRow(int col) const;
    bool checkWin(int r, int c, int who) const;
    int  aiChooseCol();
    void drop(int col);
    void notifyState();

private:
    int mBoard[ROWS * COLS];
    int mCursor{ COLS / 2 };
    int mResult{ 0 };
    int mMode{ MODE_AI };
    int mCurrentPlayer{ 1 };
    bool mTouchPending{ false };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__CONNECT4_VIEW_H__
