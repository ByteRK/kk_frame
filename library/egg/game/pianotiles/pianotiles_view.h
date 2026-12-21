/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/pianotiles/pianotiles_view.h
 * @Description: 别踩白块游戏控件（四列下落的方块，落到判定线时点击）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __PIANOTILES_VIEW_H__
#define __PIANOTILES_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>
#include <vector>

class PianoTilesView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int score, int gameOver);

    enum { COLS = 4 };

public:
    PianoTilesView(int w, int h);
    PianoTilesView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~PianoTilesView() override;

    void reset();
    void step(int deltaMs);
    void moveCursor(int dx);
    void confirm();

    int  getScore() const { return mScore; }
    bool isGameOver() const { return mGameOver; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    struct Tile {
        float y{ 0.f };
        int   col{ 0 };
    };

    int  nextColumn() const;
    void hitColumn(int col);
    void notifyState();

private:
    std::vector<Tile> mTiles;
    int  mCursor{ 0 };
    int  mScore{ 0 };
    bool mGameOver{ false };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__PIANOTILES_VIEW_H__
