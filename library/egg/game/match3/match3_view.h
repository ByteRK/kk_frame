/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/match3/match3_view.h
 * @Description: 三消棋盘控件（交换相邻宝石，三连消除）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __MATCH3_VIEW_H__
#define __MATCH3_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>

class Match3View : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int score, int timeLeft, int gameOver);

    enum { SIZE = 8, KINDS = 6, GAME_SECONDS = 60 };

public:
    Match3View(int w, int h);
    Match3View(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~Match3View() override;

    void reset();
    void tickSecond();
    void moveCursor(int dx, int dy);
    void confirm();
    int  getScore() const { return mScore; }
    int  getTimeLeft() const { return mTimeLeft; }
    bool isGameOver() const { return mGameOver; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    bool hasMatchIn(const int* board) const;
    bool hasMatch() const { return hasMatchIn(mBoard); }
    bool hasPossibleMove();
    void fillBoard();
    void resolveBoard();
    void shuffleBoard();
    bool trySwap(int a, int b);
    void selectCell(int cell);
    int  cellAt(float x, float y) const;
    void notifyState();

private:
    int  mBoard[SIZE * SIZE];
    int  mCursor{ 0 };
    int  mSelected{ -1 };
    int  mScore{ 0 };
    int  mTimeLeft{ GAME_SECONDS };
    bool mGameOver{ false };
    float mDownX{ 0.f };
    float mDownY{ 0.f };
    int   mDownCell{ -1 };
    bool  mTracking{ false };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__MATCH3_VIEW_H__
