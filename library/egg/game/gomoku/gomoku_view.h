/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/gomoku/gomoku_view.h
 * @Description: 五子棋棋盘控件（人机 / 双人对战）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __GOMOKU_VIEW_H__
#define __GOMOKU_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>
#include <vector>

class GomokuView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int result);  // 0 进行中，1 X 胜，2 O 胜，3 平局

    enum Mode { MODE_AI = 0, MODE_PVP = 1 };
    enum { SIZE = 15, WIN_LEN = 5 };

public:
    GomokuView(int w, int h);
    GomokuView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~GomokuView() override;

    void reset();
    void setMode(int mode);
    int  getMode() const { return mMode; }
    int  getCurrentPlayer() const { return mCurrentPlayer; }
    int  getResult() const { return mResult; }
    int  getLastMove() const { return mLastMove; }
    void moveCursor(int dx, int dy);
    void confirm();
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    bool inBoard(int r, int c) const { return r >= 0 && r < SIZE && c >= 0 && c < SIZE; }
    int  at(int r, int c) const { return mBoard[r * SIZE + c]; }
    bool boardFull() const;
    bool hasNeighbor(int r, int c, int dist) const;
    bool checkWin(int r, int c, int who, std::vector<int>& line) const;
    int  evaluatePoint(int r, int c, int who) const;
    int  aiMove();
    void place(int r, int c);
    void notifyState();

private:
    int  mBoard[SIZE * SIZE];
    std::vector<int> mWinCells{ };
    int  mCursor{ (SIZE / 2) * SIZE + SIZE / 2 };
    int  mLastMove{ -1 };
    int  mResult{ 0 };
    int  mMode{ MODE_AI };
    int  mCurrentPlayer{ 1 };
    bool mTouchPending{ false };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__GOMOKU_VIEW_H__
