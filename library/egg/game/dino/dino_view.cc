/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/dino/dino_view.cc
 * @Description: 恐龙快跑游戏控件（跳跃躲避仙人掌）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "dino_view.h"
#include "egg_style.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>
#include <string>

DECLARE_WIDGET(DinoView);

namespace {

    const float WORLD_W = 520.f;
    const float WORLD_H = 400.f;
    const float GROUND_Y = 330.f;
    const float DINO_X = 70.f;
    const float DINO_W = 32.f;
    const float DINO_H = 42.f;
    const float GRAVITY = 1700.f;
    const float JUMP_V = 560.f;

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

    float speedForScore(int score) { return 200.f + std::min(180.f, score * 6.f); }

} // namespace

DinoView::DinoView(int w, int h) : View(w, h) {
    reset();
}

DinoView::DinoView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

DinoView::~DinoView() { }

void DinoView::notifyState() {
    if (mOnStateChange) mOnStateChange(mScore, mGameOver ? 1 : 0);
}

void DinoView::reset() {
    mObstacles.clear();
    mDinoY = 0.f;
    mVelY = 0.f;
    mOnGround = true;
    mDistance = 0.f;
    mSpawnMs = 1300.f;
    mScore = 0;
    mGameOver = false;
    notifyState();
    invalidate();
}

void DinoView::jump() {
    if (mGameOver || !mOnGround) return;
    mVelY = JUMP_V;
    mOnGround = false;
    invalidate();
}

void DinoView::step(int deltaMs) {
    if (mGameOver) return;
    const float dt = std::min(0.05f, std::max(0, deltaMs) / 1000.f);
    if (dt <= 0.f) return;

    const float speed = speedForScore(mScore);
    mDistance += speed * dt;

    if (!mOnGround) {
        mDinoY += mVelY * dt;
        mVelY -= GRAVITY * dt;
        if (mDinoY <= 0.f) {
            mDinoY = 0.f;
            mVelY = 0.f;
            mOnGround = true;
        }
    }

    mSpawnMs -= deltaMs;
    if (mSpawnMs <= 0.f) {
        Obstacle o;
        o.w = 16.f + static_cast<float>(randomEngine()() % 14);
        o.h = 26.f + static_cast<float>(randomEngine()() % 22);
        o.x = WORLD_W + 10.f;
        mObstacles.push_back(o);
        mSpawnMs = std::max(600.f, 1300.f - mScore * 25.f);
    }

    for (auto& o : mObstacles) o.x -= speed * dt;

    const float dinoLeft = DINO_X - DINO_W * 0.5f + 3.f;
    const float dinoRight = DINO_X + DINO_W * 0.5f - 3.f;
    const float dinoBottom = GROUND_Y - mDinoY;
    const float dinoTop = dinoBottom - DINO_H;
    for (const auto& o : mObstacles) {
        const bool overlapX = dinoLeft < o.x + o.w && dinoRight > o.x;
        const bool overlapY = dinoBottom - 4.f > GROUND_Y - o.h && dinoTop + 4.f < GROUND_Y;
        if (overlapX && overlapY) {
            mGameOver = true;
            notifyState();
            invalidate();
            return;
        }
    }

    for (size_t i = 0; i < mObstacles.size();) {
        if (mObstacles[i].x + mObstacles[i].w < DINO_X - DINO_W * 0.5f) {
            mObstacles.erase(mObstacles.begin() + i);
            ++mScore;
            notifyState();
        } else {
            ++i;
        }
    }
    invalidate();
}

bool DinoView::onTouchEvent(cdroid::MotionEvent& evt) {
    if (evt.getAction() != cdroid::MotionEvent::ACTION_DOWN) return true;
    if (mGameOver) reset();
    else jump();
    return true;
}

void DinoView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const int width = getWidth();
    const int height = getHeight();
    const double scale = std::min(width / static_cast<double>(WORLD_W),
        height / static_cast<double>(WORLD_H));
    if (scale <= 0.0) return;
    const double offX = (width - WORLD_W * scale) / 2.0;
    const double offY = (height - WORLD_H * scale) / 2.0;

    canvas.save();
    canvas.translate(offX, offY);
    canvas.scale(scale, scale);

    canvas.rectangle(0, 0, static_cast<int>(WORLD_W), static_cast<int>(WORLD_H));
    canvas.set_color(ARGB_BG_CENTER);
    canvas.fill();

    // 背景星点
    static const float stars[][2] = {
        { 60, 40 }, { 150, 90 }, { 260, 50 }, { 340, 110 }, { 430, 60 },
        { 490, 150 }, { 110, 160 }, { 300, 180 },
    };
    canvas.set_color(ARGB_GRID);
    for (const auto& s : stars) {
        canvas.begin_new_path();
        canvas.arc(s[0], s[1], 1.6, 0, 2.0 * M_PI);
        canvas.fill();
    }

    // 地面
    canvas.rectangle(0, static_cast<int>(GROUND_Y), static_cast<int>(WORLD_W),
        static_cast<int>(WORLD_H - GROUND_Y));
    canvas.set_color(ARGB_CELL);
    canvas.fill();
    canvas.set_color(ARGB_GRID);
    canvas.set_line_width(2.0);
    canvas.begin_new_path();
    canvas.move_to(0, GROUND_Y);
    canvas.line_to(WORLD_W, GROUND_Y);
    canvas.stroke();

    // 地面滚动短线
    const double offset = std::fmod(static_cast<double>(mDistance), 60.0);
    canvas.set_color(ARGB_BORDER);
    for (double x = -60.0 + offset; x < WORLD_W; x += 60.0) {
        canvas.rectangle(static_cast<int>(x), static_cast<int>(GROUND_Y + 10.0), 22, 3);
        canvas.fill();
    }

    // 仙人掌
    for (const auto& o : mObstacles) {
        const double y = GROUND_Y - o.h;
        drawRoundRect(canvas, o.x, y, o.w, o.h, 4.0);
        canvas.set_color(ARGB_GREEN);
        canvas.fill_preserve();
        canvas.set_color(ARGB_BUTTON_TEXT);
        canvas.set_line_width(1.5);
        canvas.stroke();
        if (o.w > 20.f) {
            drawRoundRect(canvas, o.x + o.w * 0.58, y + o.h * 0.22,
                o.w * 0.42, o.h * 0.34, 3.0);
            canvas.set_color(ARGB_GREEN);
            canvas.fill_preserve();
            canvas.set_color(ARGB_BUTTON_TEXT);
            canvas.set_line_width(1.2);
            canvas.stroke();
        }
    }

    // 小恐龙
    {
        const double bx = DINO_X - DINO_W * 0.5f;
        const double by = GROUND_Y - mDinoY - DINO_H;
        canvas.set_color(ARGB_CYAN);
        drawRoundRect(canvas, bx, by + 8.0, 24.0, 24.0, 5.0);   // 身体
        canvas.fill();
        drawRoundRect(canvas, bx + 14.0, by, 18.0, 18.0, 5.0);  // 头
        canvas.fill();
        drawRoundRect(canvas, bx - 6.0, by + 15.0, 10.0, 8.0, 3.0); // 尾巴
        canvas.fill();
        // 腿：地面跑步时交替摆动，跳跃时收起
        const int frame = static_cast<int>(mDistance / 16.0) % 2;
        const double legY = by + 31.0;
        if (mOnGround) {
            drawRoundRect(canvas, bx + (frame ? 3.0 : 12.0), legY, 7.0, 11.0, 2.0);
            canvas.fill();
            drawRoundRect(canvas, bx + (frame ? 13.0 : 3.0), legY, 7.0, 9.0, 2.0);
            canvas.fill();
        } else {
            drawRoundRect(canvas, bx + 4.0, legY - 2.0, 7.0, 8.0, 2.0);
            canvas.fill();
            drawRoundRect(canvas, bx + 13.0, legY - 2.0, 7.0, 8.0, 2.0);
            canvas.fill();
        }
        // 眼睛
        canvas.set_color(ARGB_TEXT);
        canvas.begin_new_path();
        canvas.arc(bx + 26.0, by + 6.0, 2.6, 0, 2.0 * M_PI);
        canvas.fill();
        canvas.set_color(ARGB_BUTTON_TEXT);
        canvas.begin_new_path();
        canvas.arc(bx + 27.0, by + 6.0, 1.2, 0, 2.0 * M_PI);
        canvas.fill();
    }

    drawText(canvas, std::to_string(mScore), WORLD_W - 180.0, 12.0, 160.0, 44.0, 32.0,
        ARGB_TEXT, "@font/bebas", Gravity::RIGHT | Gravity::CENTER_VERTICAL);

    if (mGameOver) {
        drawOverlay(canvas, 0, 0, WORLD_W, WORLD_H, "GAME OVER", "点击 / 回车 重新开始");
    }

    canvas.restore();
}
