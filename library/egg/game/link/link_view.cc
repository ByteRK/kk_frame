/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/link/link_view.cc
 * @Description: 连连看棋盘控件（相同图案两次转弯内连线消除）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "link_view.h"
#include "egg_style.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <random>
#include <string>
#include <vector>

DECLARE_WIDGET(LinkView);

namespace {

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

} // namespace

LinkView::LinkView(int w, int h) : View(w, h) {
    reset();
}

LinkView::LinkView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

LinkView::~LinkView() { }

void LinkView::notifyState() {
    if (mOnStateChange) mOnStateChange(mRemaining);
}

bool LinkView::straightClear(int r1, int c1, int r2, int c2) const {
    if (r1 == r2) {
        if (c1 == c2) return true;
        const int from = std::min(c1, c2) + 1;
        const int to = std::max(c1, c2);
        for (int c = from; c < to; ++c)
            if (mGrid[r1 * PW + c] != 0) return false;
        return true;
    }
    if (c1 == c2) {
        const int from = std::min(r1, r2) + 1;
        const int to = std::max(r1, r2);
        for (int r = from; r < to; ++r)
            if (mGrid[r * PW + c1] != 0) return false;
        return true;
    }
    return false;
}

bool LinkView::canConnectOneTurn(int r1, int c1, int r2, int c2) const {
    if (straightClear(r1, c1, r2, c2)) return true;
    if (mGrid[r1 * PW + c2] == 0
        && straightClear(r1, c1, r1, c2) && straightClear(r1, c2, r2, c2)) return true;
    if (mGrid[r2 * PW + c1] == 0
        && straightClear(r1, c1, r2, c1) && straightClear(r2, c1, r2, c2)) return true;
    return false;
}

bool LinkView::canConnect(int a, int b) const {
    if (a == b || a < 0 || b < 0 || a >= TOTAL || b >= TOTAL) return false;
    const int ar = a / COLS + 1, ac = a % COLS + 1;
    const int br = b / COLS + 1, bc = b % COLS + 1;
    const int va = mGrid[ar * PW + ac];
    const int vb = mGrid[br * PW + bc];
    if (va == 0 || va != vb) return false;

    if (canConnectOneTurn(ar, ac, br, bc)) return true;

    // 两次转弯：从起点直线到达某个空格，再经至多一次转弯到达终点
    for (int r = 0; r < PH; ++r) {
        for (int c = 0; c < PW; ++c) {
            if (mGrid[r * PW + c] != 0) continue;
            if (r != ar && c != ac) continue;
            if (!straightClear(ar, ac, r, c)) continue;
            if (canConnectOneTurn(r, c, br, bc)) return true;
        }
    }
    return false;
}

bool LinkView::findAnyLink() const {
    for (int a = 0; a < TOTAL; ++a) {
        const int va = mGrid[(a / COLS + 1) * PW + (a % COLS + 1)];
        if (va == 0) continue;
        for (int b = a + 1; b < TOTAL; ++b) {
            const int vb = mGrid[(b / COLS + 1) * PW + (b % COLS + 1)];
            if (vb == 0 || vb != va) continue;
            if (canConnect(a, b)) return true;
        }
    }
    return false;
}

void LinkView::shuffleRemaining() {
    std::vector<int> cells;
    std::vector<int> values;
    for (int r = 1; r <= ROWS; ++r) {
        for (int c = 1; c <= COLS; ++c) {
            const int v = mGrid[r * PW + c];
            if (v == 0) continue;
            cells.push_back(r * PW + c);
            values.push_back(v);
        }
    }
    if (cells.empty()) return;
    for (int attempt = 0; attempt < 200; ++attempt) {
        std::shuffle(values.begin(), values.end(), randomEngine());
        for (size_t i = 0; i < cells.size(); ++i) mGrid[cells[i]] = values[i];
        if (findAnyLink()) return;
    }
}

void LinkView::reset() {
    memset(mGrid, 0, sizeof(mGrid));
    std::vector<int> values;
    for (int k = 1; k <= KINDS; ++k)
        for (int n = 0; n < TOTAL / KINDS; ++n) values.push_back(k);
    std::shuffle(values.begin(), values.end(), randomEngine());
    int idx = 0;
    for (int r = 1; r <= ROWS; ++r)
        for (int c = 1; c <= COLS; ++c)
            mGrid[r * PW + c] = values[idx++];

    mCursor = 0;
    mSelected = -1;
    mRemaining = TOTAL;
    mResult = 0;
    if (!findAnyLink()) shuffleRemaining();
    notifyState();
    invalidate();
}

void LinkView::removePair(int a, int b) {
    mGrid[(a / COLS + 1) * PW + (a % COLS + 1)] = 0;
    mGrid[(b / COLS + 1) * PW + (b % COLS + 1)] = 0;
    mRemaining -= 2;
    mSelected = -1;
    if (mRemaining <= 0) {
        mRemaining = 0;
        mResult = 1;
    } else if (!findAnyLink()) {
        shuffleRemaining();
    }
    notifyState();
    invalidate();
}

void LinkView::tapCell(int cell) {
    if (mResult != 0 || cell < 0 || cell >= TOTAL) return;
    const int r = cell / COLS + 1, c = cell % COLS + 1;
    const int value = mGrid[r * PW + c];
    if (value == 0) return;

    if (mSelected < 0) {
        mSelected = cell;
    } else if (mSelected == cell) {
        mSelected = -1;
    } else {
        const int sr = mSelected / COLS + 1, sc = mSelected % COLS + 1;
        if (mGrid[sr * PW + sc] == value && canConnect(mSelected, cell)) {
            removePair(mSelected, cell);
            return;
        }
        mSelected = cell;
    }
    invalidate();
}

void LinkView::moveCursor(int dx, int dy) {
    if (mResult != 0) return;
    int row = mCursor / COLS;
    int col = mCursor % COLS;
    row = std::max(0, std::min(ROWS - 1, row + dy));
    col = std::max(0, std::min(COLS - 1, col + dx));
    mCursor = row * COLS + col;
    invalidate();
}

void LinkView::confirm() {
    if (mResult != 0) return;
    tapCell(mCursor);
}

int LinkView::cellAt(float x, float y) const {
    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return -1;
    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.035;
    const double gap = side * 0.008;
    const double cell = (side - margin * 2.0 - gap * (COLS - 1)) / COLS;
    if (cell <= 0) return -1;
    const double x0 = x - (left + margin);
    const double y0 = y - (top + margin);
    if (x0 < 0 || y0 < 0) return -1;
    const int col = static_cast<int>(x0 / (cell + gap));
    const int row = static_cast<int>(y0 / (cell + gap));
    if (row < 0 || row >= ROWS || col < 0 || col >= COLS) return -1;
    if (x0 - col * (cell + gap) > cell || y0 - row * (cell + gap) > cell) return -1;
    return row * COLS + col;
}

bool LinkView::onTouchEvent(cdroid::MotionEvent& evt) {
    if (evt.getAction() != cdroid::MotionEvent::ACTION_UP) return true;
    if (mResult != 0) {
        reset();
        return true;
    }
    const int cell = cellAt(evt.getX(), evt.getY());
    if (cell < 0) return true;
    mCursor = cell;
    tapCell(cell);
    return true;
}

void LinkView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return;
    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double margin = side * 0.035;
    const double gap = side * 0.008;
    const double cell = (side - margin * 2.0 - gap * (COLS - 1)) / COLS;
    if (cell <= 0) return;
    const double gx = left + margin;
    const double gy = top + margin;

    static const uint32_t kColors[KINDS] = {
        ARGB_CYAN, ARGB_PINK, ARGB_YELLOW, ARGB_GREEN, ARGB_ORANGE,
        ARGB_PURPLE, ARGB_BLUE, ARGB_TEXT_MUTED, ARGB_TEXT,
    };

    drawBoardBackground(canvas, left, top, side, side);

    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            const int idx = r * COLS + c;
            const int value = mGrid[(r + 1) * PW + (c + 1)];
            if (value == 0) continue;
            const double x = gx + c * (cell + gap);
            const double y = gy + r * (cell + gap);
            drawRoundRect(canvas, x, y, cell, cell, cell * 0.14);
            canvas.set_color(kColors[(value - 1) % KINDS]);
            canvas.fill_preserve();
            canvas.set_color(ARGB_BUTTON_TEXT);
            canvas.set_line_width(std::max(1.0, side * 0.002));
            canvas.stroke();
            const std::string symbol(1, static_cast<char>('A' + (value - 1) % KINDS));
            drawText(canvas, symbol, static_cast<int>(x), static_cast<int>(y),
                static_cast<int>(cell), static_cast<int>(cell),
                static_cast<int>(cell * 0.50), ARGB_BUTTON_TEXT, "@font/bold", Gravity::CENTER);
        }
    }

    if (mResult == 0) {
        if (mSelected >= 0) {
            const int r = mSelected / COLS, c = mSelected % COLS;
            drawRoundRect(canvas, gx + c * (cell + gap) + cell * 0.04,
                gy + r * (cell + gap) + cell * 0.04, cell * 0.92, cell * 0.92, cell * 0.14);
            canvas.set_color(ARGB_TEXT);
            canvas.set_line_width(std::max(2.0, cell * 0.06));
            canvas.stroke();
        }
        const int r = mCursor / COLS, c = mCursor % COLS;
        drawRoundRect(canvas, gx + c * (cell + gap) + cell * 0.02,
            gy + r * (cell + gap) + cell * 0.02, cell * 0.96, cell * 0.96, cell * 0.14);
        canvas.set_color(ARGB_YELLOW);
        canvas.set_line_width(std::max(2.0, cell * 0.06));
        canvas.stroke();
    } else {
        drawOverlay(canvas, left, top, side, side, "YOU WIN", "点击 / 回车 重新开始");
    }
}
