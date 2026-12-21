/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/tetris/tetris_view.h
 * @Description: 俄罗斯方块棋盘控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __TETRIS_VIEW_H__
#define __TETRIS_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>

class TetrisView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int score, int lines);

    enum { COLS = 10, ROWS = 20 };

public:
    TetrisView(int w, int h);
    TetrisView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~TetrisView() override;

    void reset();
    void step();
    void moveLeft();
    void moveRight();
    void rotate();
    void softDrop();

    int  getScore() const { return mScore; }
    int  getLines() const { return mLines; }
    bool isGameOver() const { return mGameOver; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    bool collide(const int shape[4][4], int x, int y) const;
    void spawnPiece();
    void lockPiece();
    void clearLines();
    void notifyState();

private:
    int   mGrid[ROWS][COLS];
    int   mPiece[4][4];
    int   mPieceX{ 3 };
    int   mPieceY{ 0 };
    int   mColorIdx{ 1 };
    int   mScore{ 0 };
    int   mLines{ 0 };
    bool  mGameOver{ false };
    bool  mTracking{ false };
    float mDownX{ 0.f };
    float mDownY{ 0.f };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__TETRIS_VIEW_H__
