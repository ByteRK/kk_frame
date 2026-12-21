/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/2048/game_2048_view.h
 * @Description: 2048 彩蛋小游戏棋盘控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __GAME_2048_VIEW_H__
#define __GAME_2048_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>

class Game2048View : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnScoreChange, int);
    DECLARE_UIEVENT(void, OnGameOver, int);
    DECLARE_UIEVENT(void, OnWin, int);

    enum Direction {
        DIR_UP = 0,     // 上
        DIR_DOWN,       // 下
        DIR_LEFT,       // 左
        DIR_RIGHT,      // 右
    };

    enum { SIZE = 4 };  // 棋盘边长（4×4）

public:
    Game2048View(int w, int h);
    Game2048View(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~Game2048View() override;

    void reset();                       // 重新开始
    bool move(int direction);           // 按方向移动，返回是否发生移动
    int  getScore() const;              // 当前分数
    bool isGameOver() const;            // 是否已经无路可走

    void setOnScoreChange(OnScoreChange cb);
    void setOnGameOver(OnGameOver cb);
    void setOnWin(OnWin cb);

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    int   mCells[SIZE][SIZE];           // 棋盘数据（0 表示空）
    int   mScore{ 0 };                  // 当前分数
    bool  mGameOver{ false };           // 游戏结束标志
    bool  mWinNotified{ false };        // 2048 提示是否已经触发过

    float mDownX{ 0.f };                // 滑动起点 X
    float mDownY{ 0.f };                // 滑动起点 Y
    bool  mTracking{ false };           // 是否正在跟踪滑动

    OnScoreChange mOnScoreChange{ nullptr };
    OnGameOver   mOnGameOver{ nullptr };
    OnWin        mOnWin{ nullptr };

private:
    bool spawnTile();                                   // 在空位生成新方块
    bool hasMoves() const;                              // 是否还有可行操作
    bool slideLine(int line[SIZE], int& gained) const;  // 单行/单列滑动合并
    bool doMove(int direction, int& gained);            // 执行滑动
    void drawTile(cdroid::Canvas& canvas, int value, double x, double y, double size) const;
};

#endif // !__GAME_2048_VIEW_H__
