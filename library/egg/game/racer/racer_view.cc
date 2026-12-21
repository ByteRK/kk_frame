/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/racer/racer_view.cc
 * @Description: 赛车躲避游戏控件（三车道切换躲避车辆）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "racer_view.h"
#include "egg_style.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>

DECLARE_WIDGET(RacerView);

namespace {

    const float WORLD_W = 320.f;
    const float WORLD_H = 420.f;
    const float ROAD_L = 40.f;
    const float ROAD_R = 280.f;
    const float LANE_W = 80.f;
    const float CAR_W = 44.f;
    const float CAR_H = 68.f;
    const float PLAYER_TOP = 330.f;
    const int   COLOR_COUNT = 5;

    float laneCenter(int lane) { return ROAD_L + (lane + 0.5f) * LANE_W; }
    float speedForScore(int score) { return 180.f + std::min(200.f, score * 4.f); }
    float intervalForScore(int score) { return std::max(380.f, 880.f - score * 6.f); }

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

} // namespace

RacerView::RacerView(int w, int h) : View(w, h) {
    reset();
}

RacerView::RacerView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

RacerView::~RacerView() { }

void RacerView::notifyState() {
    if (mOnStateChange) mOnStateChange(mScore, mGameOver ? 1 : 0);
}

void RacerView::reset() {
    mPlayerX = laneCenter(1);
    mTargetLane = 1;
    mDistance = 0.f;
    mSpawnMs = 900.f;
    mScore = 0;
    mGameOver = false;
    mTracking = false;
    mObstacles.clear();
    notifyState();
    invalidate();
}

void RacerView::changeLane(int delta) {
    if (mGameOver) return;
    mTargetLane = std::max(0, std::min(LANES - 1, mTargetLane + delta));
    invalidate();
}

void RacerView::spawn() {
    Obstacle o;
    o.lane = static_cast<int>(randomEngine()() % LANES);
    o.y = -CAR_H;
    o.color = static_cast<int>(randomEngine()() % COLOR_COUNT);
    // 尽量不在同一车道刚生成的障碍附近再生成
    for (int attempt = 0; attempt < 6; ++attempt) {
        bool blocked = false;
        for (const auto& ob : mObstacles) {
            if (ob.lane == o.lane && ob.y < 120.f) {
                blocked = true;
                break;
            }
        }
        if (!blocked) break;
        o.lane = (o.lane + 1) % LANES;
    }
    mObstacles.push_back(o);
}

void RacerView::step(int deltaMs) {
    if (mGameOver) return;
    const float dt = std::min(0.05f, std::max(0, deltaMs) / 1000.f);
    if (dt <= 0.f) return;
    const float speed = speedForScore(mScore);

    // 玩家车辆平滑切换车道
    const float targetX = laneCenter(mTargetLane);
    const float stepX = 620.f * dt;
    if (std::fabs(targetX - mPlayerX) <= stepX) mPlayerX = targetX;
    else mPlayerX += (targetX > mPlayerX ? stepX : -stepX);

    mDistance += speed * dt;

    mSpawnMs -= deltaMs;
    if (mSpawnMs <= 0.f) {
        spawn();
        mSpawnMs = intervalForScore(mScore);
    }

    for (auto& o : mObstacles) o.y += speed * dt;

    for (size_t i = 0; i < mObstacles.size();) {
        const Obstacle& o = mObstacles[i];
        const float ox = laneCenter(o.lane) - CAR_W * 0.5f;
        const float px = mPlayerX - CAR_W * 0.5f;
        if (std::fabs(px - ox) < CAR_W * 0.86f
            && o.y + CAR_H > PLAYER_TOP + 4.f && o.y < PLAYER_TOP + CAR_H - 4.f) {
            mGameOver = true;
            notifyState();
            invalidate();
            return;
        }
        if (o.y > WORLD_H + 4.f) {
            mObstacles.erase(mObstacles.begin() + i);
            ++mScore;
            notifyState();
        } else {
            ++i;
        }
    }
    invalidate();
}

bool RacerView::onTouchEvent(cdroid::MotionEvent& evt) {
    const int width = getWidth();
    const int height = getHeight();
    const double scale = std::min(width / static_cast<double>(WORLD_W),
        height / static_cast<double>(WORLD_H));
    const double offX = scale > 0.0 ? (width - WORLD_W * scale) / 2.0 : 0.0;
    const double offY = scale > 0.0 ? (height - WORLD_H * scale) / 2.0 : 0.0;

    switch (evt.getAction()) {
    case cdroid::MotionEvent::ACTION_DOWN:
        if (mGameOver) {
            reset();
            return true;
        }
        mDownX = evt.getX();
        mDownY = evt.getY();
        mTracking = true;
        return true;
    case cdroid::MotionEvent::ACTION_UP: {
        if (!mTracking) return true;
        mTracking = false;
        if (mGameOver) return true;
        const float dx = evt.getX() - mDownX;
        const float dy = evt.getY() - mDownY;
        const double side = std::min(getWidth(), getHeight());
        const float threshold = std::max(16.f, static_cast<float>(side) * 0.05f);
        if (std::fabs(dx) > threshold && std::fabs(dx) >= std::fabs(dy)) {
            changeLane(dx > 0 ? 1 : -1);
        } else if (std::fabs(dy) <= threshold && scale > 0.0) {
            // 轻点：直接选择点击所在的车道
            const float wx = static_cast<float>((evt.getX() - offX) / scale);
            if (wx >= ROAD_L && wx <= ROAD_R) {
                const int lane = std::max(0, std::min(LANES - 1,
                    static_cast<int>((wx - ROAD_L) / LANE_W)));
                mTargetLane = lane;
                invalidate();
            }
        }
        return true;
    }
    case cdroid::MotionEvent::ACTION_CANCEL:
        mTracking = false;
        return true;
    default:
        return true;
    }
}

void RacerView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const int width = getWidth();
    const int height = getHeight();
    const double scale = std::min(width / static_cast<double>(WORLD_W),
        height / static_cast<double>(WORLD_H));
    if (scale <= 0.0) return;
    const double offX = (width - WORLD_W * scale) / 2.0;
    const double offY = (height - WORLD_H * scale) / 2.0;

    static const uint32_t kCarColors[COLOR_COUNT] = {
        ARGB_PINK, ARGB_YELLOW, ARGB_GREEN, ARGB_ORANGE, ARGB_PURPLE,
    };

    canvas.save();
    canvas.translate(offX, offY);
    canvas.scale(scale, scale);

    canvas.rectangle(0, 0, static_cast<int>(WORLD_W), static_cast<int>(WORLD_H));
    canvas.set_color(ARGB_BG_TOP);
    canvas.fill();

    canvas.rectangle(static_cast<int>(ROAD_L), 0,
        static_cast<int>(ROAD_R - ROAD_L), static_cast<int>(WORLD_H));
    canvas.set_color(ARGB_SCREEN);
    canvas.fill();

    canvas.set_color(ARGB_BORDER);
    canvas.set_line_width(2.0);
    canvas.begin_new_path();
    canvas.move_to(ROAD_L, 0);
    canvas.line_to(ROAD_L, WORLD_H);
    canvas.move_to(ROAD_R, 0);
    canvas.line_to(ROAD_R, WORLD_H);
    canvas.stroke();

    // 车道虚线
    const double dashPeriod = 44.0;
    const double offset = std::fmod(static_cast<double>(mDistance), dashPeriod);
    canvas.set_color(ARGB_GRID);
    for (int i = 1; i < LANES; ++i) {
        const double x = ROAD_L + i * LANE_W;
        for (double y = -dashPeriod + offset; y < WORLD_H; y += dashPeriod) {
            canvas.rectangle(static_cast<int>(x - 3.0), static_cast<int>(y), 6, 22);
            canvas.fill();
        }
    }

    // 障碍车辆
    for (const auto& o : mObstacles) {
        const double x = laneCenter(o.lane) - CAR_W * 0.5f;
        drawRoundRect(canvas, x, o.y, CAR_W, CAR_H, 8.0);
        canvas.set_color(kCarColors[o.color % COLOR_COUNT]);
        canvas.fill();
        drawRoundRect(canvas, x + 9.0, o.y + 11.0, CAR_W - 18.0, 18.0, 4.0);
        canvas.set_color(ARGB_BUTTON_TEXT);
        canvas.fill();
    }

    // 玩家车辆
    {
        const double x = mPlayerX - CAR_W * 0.5f;
        const double y = PLAYER_TOP;
        drawRoundRect(canvas, x - 3.0, y + 10.0, 6.0, 18.0, 2.0);
        canvas.set_color(ARGB_BUTTON_TEXT);
        canvas.fill();
        drawRoundRect(canvas, x + CAR_W - 3.0, y + 10.0, 6.0, 18.0, 2.0);
        canvas.fill();
        drawRoundRect(canvas, x - 3.0, y + CAR_H - 28.0, 6.0, 18.0, 2.0);
        canvas.fill();
        drawRoundRect(canvas, x + CAR_W - 3.0, y + CAR_H - 28.0, 6.0, 18.0, 2.0);
        canvas.fill();
        drawRoundRect(canvas, x, y, CAR_W, CAR_H, 8.0);
        canvas.set_color(ARGB_CYAN);
        canvas.fill_preserve();
        canvas.set_color(ARGB_BORDER_BRIGHT);
        canvas.set_line_width(1.5);
        canvas.stroke();
        drawRoundRect(canvas, x + 9.0, y + 11.0, CAR_W - 18.0, 18.0, 4.0);
        canvas.set_color(ARGB_BUTTON_TEXT);
        canvas.fill();
        drawRoundRect(canvas, x + 9.0, y + CAR_H - 26.0, CAR_W - 18.0, 12.0, 3.0);
        canvas.fill();
    }

    if (mGameOver) {
        drawOverlay(canvas, 0, 0, WORLD_W, WORLD_H, "GAME OVER", "点击 / 回车 重新开始");
    }

    canvas.restore();
}
