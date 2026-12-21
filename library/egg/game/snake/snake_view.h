/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/snake/snake_view.h
 * @Description: 贪吃蛇棋盘控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __SNAKE_VIEW_H__
#define __SNAKE_VIEW_H__

#include <view/view.h>
#include <deque>
#include <functional>
#include <utility>

class SnakeView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnScoreChange, int score);

    enum Direction {
        DIR_UP = 0,
        DIR_DOWN,
        DIR_LEFT,
        DIR_RIGHT,
    };

    enum { GRID = 20 };

public:
    SnakeView(int w, int h);
    SnakeView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~SnakeView() override;

    void reset();
    void step();
    void turn(int direction);

    bool isGameOver() const { return mGameOver; }
    int  getScore() const { return mScore; }
    void setOnScoreChange(OnScoreChange cb) { mOnScoreChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    void spawnFood();
    bool occupied(int x, int y) const;

private:
    std::deque<std::pair<int, int>> mSnake;
    int  mDir{ DIR_RIGHT };
    int  mNextDir{ DIR_RIGHT };
    std::pair<int, int> mFood{ 0, 0 };
    int  mScore{ 0 };
    bool mGameOver{ false };
    float mDownX{ 0.f };
    float mDownY{ 0.f };
    bool  mTracking{ false };
    OnScoreChange mOnScoreChange{ nullptr };
};

#endif // !__SNAKE_VIEW_H__
