/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/link/link_view.h
 * @Description: 连连看棋盘控件（相同图案两次转弯内连线消除）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __LINK_VIEW_H__
#define __LINK_VIEW_H__

#include <view/view.h>
#include <functional>
#include <utility>

class LinkView : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnStateChange, int remaining);

    enum { COLS = 6, ROWS = 6, TOTAL = COLS * ROWS, KINDS = 9 };
    enum { PW = COLS + 2, PH = ROWS + 2 };

public:
    LinkView(int w, int h);
    LinkView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~LinkView() override;

    void reset();
    void moveCursor(int dx, int dy);
    void confirm();
    int  getRemaining() const { return mRemaining; }
    int  getResult() const { return mResult; }
    void setOnStateChange(OnStateChange cb) { mOnStateChange = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    bool straightClear(int r1, int c1, int r2, int c2) const;
    bool canConnectOneTurn(int r1, int c1, int r2, int c2) const;
    bool canConnect(int a, int b) const;
    bool findAnyLink() const;
    void removePair(int a, int b);
    void shuffleRemaining();
    void tapCell(int cell);
    int  cellAt(float x, float y) const;
    void notifyState();

private:
    int mGrid[PH * PW];
    int mCursor{ 0 };
    int mSelected{ -1 };
    int mRemaining{ TOTAL };
    int mResult{ 0 };
    OnStateChange mOnStateChange{ nullptr };
};

#endif // !__LINK_VIEW_H__
