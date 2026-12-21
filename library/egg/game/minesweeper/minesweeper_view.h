/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/minesweeper/minesweeper_view.h
 * @Description: 扫雷棋盘控件（点击翻开，长按插旗）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __MINESWEEPER_VIEW_H__
#define __MINESWEEPER_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>
#include <cstdint>

class MinesweeperView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int flagsLeft, int seconds, int result);  // 0 进行中，1 胜利，2 失败

    enum { COLS = 9, ROWS = 9, MINES = 10, LONG_PRESS_MS = 500 };
    enum Result { PLAYING = 0, WON = 1, LOST = 2 };

public:
    MinesweeperView(int w, int h);
    MinesweeperView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~MinesweeperView() override;

    void reset();
    void moveCursor(int dx, int dy);
    void confirm();
    void toggleFlag();
    void tickSecond();
    bool pollLongPress();

    int  getFlagsLeft() const { return MINES - mFlagCount; }
    int  getSeconds() const { return mSeconds; }
    int  getResult() const { return mResult; }
    bool isStarted() const { return mStarted; }
    bool isGameOver() const { return mResult != PLAYING; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    bool inBoard(int r, int c) const { return r >= 0 && r < ROWS && c >= 0 && c < COLS; }
    int  cellAt(float x, float y) const;
    void placeMines(int safeIndex);
    void reveal(int index);
    void floodReveal(int start);
    void flag(int index);
    void checkWin();
    void notifyState();

private:
    bool mMines[ROWS * COLS];
    bool mRevealed[ROWS * COLS];
    bool mFlagged[ROWS * COLS];
    int  mAdjacent[ROWS * COLS];
    int  mCursor{ (ROWS / 2) * COLS + COLS / 2 };
    int  mFlagCount{ 0 };
    int  mRevealedCount{ 0 };
    int  mResult{ PLAYING };
    int  mSeconds{ 0 };
    int  mExploded{ -1 };
    bool mStarted{ false };

    // 长按插旗状态
    bool    mPressing{ false };
    bool    mLongFired{ false };
    int     mPressCell{ -1 };
    float   mDownX{ 0.f };
    float   mDownY{ 0.f };
    int64_t mDownTime{ 0 };

    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__MINESWEEPER_VIEW_H__
