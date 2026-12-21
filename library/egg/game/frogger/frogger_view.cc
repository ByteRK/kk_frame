/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/frogger/frogger_view.cc
 * @Description: 青蛙过河游戏控件（穿过马路与河流到达 3 个家）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "frogger_view.h"
#include "egg_style.h"

#include <algorithm>
#include <cmath>
#include <string>

DECLARE_WIDGET(FroggerView);

namespace {

    const int   CELL = 28;
    const int   COLS = FroggerView::COLS;
    const int   ROWS = FroggerView::ROWS;
    const float WORLD = CELL * COLS;
    const float CAR_W = 54.f;
    const float LOG_W = 84.f;
    const int   HOME_COLS[3] = { 2, 7, 12 };
    const float kCarSpeeds[5] = { 70.f, -95.f, 115.f, -85.f, 130.f };
    const float kLogSpeeds[5] = { -40.f, 58.f, -68.f, 50.f, 76.f };

    float homeCenterX(int i) { return (HOME_COLS[i] + 0.5f) * CELL; }

} // namespace

FroggerView::FroggerView(int w, int h) : View(w, h) {
    reset();
}

FroggerView::FroggerView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

FroggerView::~FroggerView() { }

void FroggerView::notifyState() {
    if (mOnStateChange) mOnStateChange(mScore, mLives, mHomes, mResult);
}

void FroggerView::buildLanes() {
    for (int i = 0; i < 5; ++i) {
        mCars[i].clear();
        const float spacing = (WORLD + 40.f + CAR_W) / 3.f;
        for (int n = 0; n < 3; ++n) {
            Mover c;
            c.w = CAR_W;
            c.speed = kCarSpeeds[i];
            c.x = -CAR_W - 20.f + n * spacing;
            mCars[i].push_back(c);
        }
        mLogs[i].clear();
        const float logSpacing = (WORLD + 40.f + LOG_W) / 3.f;
        for (int n = 0; n < 3; ++n) {
            Mover l;
            l.w = LOG_W;
            l.speed = kLogSpeeds[i];
            l.x = -LOG_W - 20.f + n * logSpacing;
            mLogs[i].push_back(l);
        }
    }
}

void FroggerView::reset() {
    mRow = 13;
    mX = 7.5f * CELL;
    mScore = 0;
    mLives = 3;
    mHomes = 0;
    mResult = 0;
    mTracking = false;
    for (int i = 0; i < 3; ++i) mHomesFilled[i] = false;
    buildLanes();
    notifyState();
    invalidate();
}

void FroggerView::respawn() {
    mRow = 13;
    mX = 7.5f * CELL;
}

void FroggerView::loseLife() {
    --mLives;
    if (mLives <= 0) {
        mLives = 0;
        mResult = 2;
    } else {
        respawn();
    }
    notifyState();
    invalidate();
}

void FroggerView::landHome() {
    bool landed = false;
    for (int i = 0; i < 3; ++i) {
        if (!mHomesFilled[i] && std::fabs(mX - homeCenterX(i)) <= CELL * 0.65f) {
            mHomesFilled[i] = true;
            ++mHomes;
            mScore += 100;
            landed = true;
            break;
        }
    }
    if (landed) {
        if (mHomes >= 3) {
            mScore += 200;
            mResult = 1;
        } else {
            respawn();
        }
        notifyState();
        invalidate();
        return;
    }
    loseLife();
}

void FroggerView::move(int dx, int dy) {
    if (mResult != 0) return;
    mRow = std::max(0, std::min(ROWS - 1, mRow + dy));
    mX = std::max(CELL * 0.5f, std::min(WORLD - CELL * 0.5f, mX + dx * CELL));
    if (mRow == 0) {
        landHome();
        return;
    }
    invalidate();
}

void FroggerView::step(int deltaMs) {
    if (mResult != 0) return;
    const float dt = std::min(0.05f, std::max(0, deltaMs) / 1000.f);
    if (dt <= 0.f) return;

    for (int i = 0; i < 5; ++i) {
        for (auto& c : mCars[i]) {
            c.x += c.speed * dt;
            if (c.speed >= 0.f && c.x > WORLD + 20.f) c.x = -c.w - 20.f;
            if (c.speed < 0.f && c.x + c.w < -20.f) c.x = WORLD + 20.f;
        }
        for (auto& l : mLogs[i]) {
            l.x += l.speed * dt;
            if (l.speed >= 0.f && l.x > WORLD + 20.f) l.x = -l.w - 20.f;
            if (l.speed < 0.f && l.x + l.w < -20.f) l.x = WORLD + 20.f;
        }
    }

    if (mRow >= 1 && mRow <= 5) {
        // 河道：必须踩到浮木，并随浮木一起移动
        const int lane = mRow - 1;
        bool onLog = false;
        for (const auto& l : mLogs[lane]) {
            if (mX >= l.x && mX <= l.x + l.w) {
                mX += l.speed * dt;
                onLog = true;
                break;
            }
        }
        if (!onLog) {
            loseLife();
            return;
        }
        mX = std::max(CELL * 0.5f, std::min(WORLD - CELL * 0.5f, mX));
    } else if (mRow >= 7 && mRow <= 11) {
        // 马路：撞到车辆损失一条命
        const int lane = mRow - 7;
        for (const auto& c : mCars[lane]) {
            if (mX + CELL * 0.30f > c.x && mX - CELL * 0.30f < c.x + c.w) {
                loseLife();
                return;
            }
        }
    }
    invalidate();
}

bool FroggerView::onTouchEvent(cdroid::MotionEvent& evt) {
    switch (evt.getAction()) {
    case cdroid::MotionEvent::ACTION_DOWN:
        mDownX = evt.getX();
        mDownY = evt.getY();
        mTracking = true;
        return true;
    case cdroid::MotionEvent::ACTION_UP: {
        if (!mTracking) return true;
        mTracking = false;
        if (mResult != 0) {
            reset();
            return true;
        }
        const float dx = evt.getX() - mDownX;
        const float dy = evt.getY() - mDownY;
        const double side = std::min(getWidth(), getHeight());
        const float threshold = std::max(16.f, static_cast<float>(side) * 0.045f);
        if (std::fabs(dx) < threshold && std::fabs(dy) < threshold) {
            move(0, -1);
            return true;
        }
        if (std::fabs(dx) > std::fabs(dy)) move(dx > 0 ? 1 : -1, 0);
        else move(0, dy > 0 ? 1 : -1);
        return true;
    }
    case cdroid::MotionEvent::ACTION_CANCEL:
        mTracking = false;
        return true;
    default:
        return true;
    }
}

void FroggerView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const int width = getWidth();
    const int height = getHeight();
    const double scale = std::min(width / static_cast<double>(WORLD),
        height / static_cast<double>(WORLD));
    if (scale <= 0.0) return;
    const double offX = (width - WORLD * scale) / 2.0;
    const double offY = (height - WORLD * scale) / 2.0;

    canvas.save();
    canvas.translate(offX, offY);
    canvas.scale(scale, scale);

    // 区域底色：0 家 / 1-5 河 / 6 中间带 / 7-11 马路 / 12-14 起点
    for (int r = 0; r < ROWS; ++r) {
        uint32_t color = ARGB_PANEL;
        if (r == 0) color = ARGB_SCREEN;
        else if (r >= 1 && r <= 5) color = ARGB_GRID;
        else if (r >= 7 && r <= 11) color = ARGB_BG_TOP;
        canvas.rectangle(0, r * CELL, static_cast<int>(WORLD), CELL);
        canvas.set_color(color);
        canvas.fill();
    }

    // 马路车道分隔线
    canvas.set_color(ARGB_GRID_LINE);
    canvas.set_line_width(1.5);
    for (int r = 8; r <= 11; ++r) {
        canvas.begin_new_path();
        canvas.move_to(0, r * CELL);
        canvas.line_to(WORLD, r * CELL);
        canvas.stroke();
    }

    // 三个家
    for (int i = 0; i < 3; ++i) {
        const double cx = homeCenterX(i);
        drawRoundRect(canvas, cx - CELL * 0.78, CELL * 0.16, CELL * 1.56, CELL * 0.68, 4.0);
        if (mHomesFilled[i]) {
            canvas.set_color(ARGB_GREEN);
            canvas.fill();
        } else {
            canvas.set_color(ARGB_CARD);
            canvas.fill_preserve();
            canvas.set_color(ARGB_BORDER);
            canvas.set_line_width(2.0);
            canvas.stroke();
        }
    }

    // 浮木
    for (int lane = 0; lane < 5; ++lane) {
        const int row = lane + 1;
        for (const auto& l : mLogs[lane]) {
            drawRoundRect(canvas, l.x, row * CELL + CELL * 0.22, l.w, CELL * 0.56, CELL * 0.20);
            canvas.set_color(ARGB_CARD_SELECTED);
            canvas.fill_preserve();
            canvas.set_color(ARGB_BORDER_BRIGHT);
            canvas.set_line_width(1.5);
            canvas.stroke();
        }
    }

    // 车辆
    static const uint32_t carColors[5] = {
        ARGB_PINK, ARGB_YELLOW, ARGB_CYAN, ARGB_PURPLE, ARGB_ORANGE,
    };
    for (int lane = 0; lane < 5; ++lane) {
        const int row = lane + 7;
        for (const auto& c : mCars[lane]) {
            drawRoundRect(canvas, c.x, row * CELL + CELL * 0.20, c.w, CELL * 0.58, 6.0);
            canvas.set_color(carColors[lane]);
            canvas.fill();
            drawRoundRect(canvas, c.x + c.w * 0.20, row * CELL + CELL * 0.28,
                c.w * 0.60, CELL * 0.14, 3.0);
            canvas.set_color(ARGB_BUTTON_TEXT);
            canvas.fill();
        }
    }

    // 青蛙
    const double fx = mX;
    const double fy = (mRow + 0.5) * CELL;
    const double body = CELL * 0.54;
    drawRoundRect(canvas, fx - body * 0.5, fy - body * 0.5, body, body, body * 0.35);
    canvas.set_color(ARGB_GREEN);
    canvas.fill();
    canvas.set_color(ARGB_TEXT);
    canvas.begin_new_path();
    canvas.arc(fx - body * 0.20, fy - body * 0.28, body * 0.13, 0, 2.0 * M_PI);
    canvas.arc(fx + body * 0.20, fy - body * 0.28, body * 0.13, 0, 2.0 * M_PI);
    canvas.fill();
    canvas.set_color(ARGB_BUTTON_TEXT);
    canvas.begin_new_path();
    canvas.arc(fx - body * 0.20, fy - body * 0.28, body * 0.06, 0, 2.0 * M_PI);
    canvas.arc(fx + body * 0.20, fy - body * 0.28, body * 0.06, 0, 2.0 * M_PI);
    canvas.fill();

    if (mResult != 0) {
        drawOverlay(canvas, 0, 0, WORLD, WORLD,
            mResult == 1 ? "YOU WIN" : "GAME OVER",
            "点击 / 回车 重新开始");
    }

    canvas.restore();
}
