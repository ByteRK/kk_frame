/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/flappy/flappy_view.cc
 * @Description: 像素小鸟游戏控件（点击拍翅穿越水管）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "flappy_view.h"
#include "egg_style.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>
#include <string>

DECLARE_WIDGET(FlappyView);

namespace {

    // 世界坐标以高度 100 为单位，绘制时按实际高度缩放
    const float kWorldH = 100.f;
    const float kGroundY = 92.f;
    const float kBirdR = 3.2f;
    const float kGravity = 300.f;
    const float kFlapVy = -88.f;
    const float kMaxFall = 150.f;
    const float kPipeW = 12.f;
    const float kPipeGap = 25.f;
    const float kPipeSpacing = 38.f;
    const float kPipeSpeed = 36.f;

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

} // namespace

FlappyView::FlappyView(int w, int h) : View(w, h) {
    reset();
}

FlappyView::FlappyView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

FlappyView::~FlappyView() { }

float FlappyView::worldWidth() const {
    const float w = getWidth();
    const float h = getHeight();
    if (w <= 0.f || h <= 0.f) return 130.f;
    return w * kWorldH / h;
}

void FlappyView::reset() {
    mPipes.clear();
    mScore = 0;
    mState = STATE_READY;
    mBirdY = 45.f;
    mBirdVy = 0.f;
    notifyState();
    invalidate();
}

void FlappyView::notifyState() {
    if (mOnStateChange) mOnStateChange(mScore, mState);
}

void FlappyView::spawnPipe(float x) {
    Pipe p;
    p.x = x;
    p.scored = false;
    const float minCenter = kPipeGap * 0.5f + 10.f;
    const float maxCenter = kGroundY - kPipeGap * 0.5f - 8.f;
    std::uniform_real_distribution<float> dist(minCenter, maxCenter);
    p.gapCenter = dist(randomEngine());
    mPipes.push_back(p);
}

bool FlappyView::hitPipe(const Pipe& pipe) const {
    const float worldW = worldWidth();
    const float birdX = worldW * 0.26f;
    const float r = kBirdR;
    if (birdX + r <= pipe.x || birdX - r >= pipe.x + kPipeW) return false;
    const float gapTop = pipe.gapCenter - kPipeGap * 0.5f;
    const float gapBottom = pipe.gapCenter + kPipeGap * 0.5f;
    return mBirdY - r < gapTop || mBirdY + r > gapBottom;
}

void FlappyView::finish() {
    if (mState == STATE_OVER) return;
    mState = STATE_OVER;
    notifyState();
    invalidate();
}

void FlappyView::flap() {
    if (mState == STATE_OVER) reset();
    if (mState == STATE_READY) {
        mState = STATE_PLAYING;
        mPipes.clear();
        mScore = 0;
        mBirdY = 45.f;
        mBirdVy = 0.f;
        spawnPipe(worldWidth() + 2.f);
        notifyState();
    }
    mBirdVy = kFlapVy;
    invalidate();
}

void FlappyView::step(int deltaMs) {
    if (mState != STATE_PLAYING) return;
    const float dt = std::min(0.05f, std::max(0, deltaMs) / 1000.f);
    if (dt <= 0.f) return;

    const float worldW = worldWidth();

    mBirdVy = std::min(kMaxFall, mBirdVy + kGravity * dt);
    mBirdY += mBirdVy * dt;
    if (mBirdY - kBirdR < 0.f) {
        mBirdY = kBirdR;
        mBirdVy = 0.f;
    }
    if (mBirdY + kBirdR >= kGroundY) {
        mBirdY = kGroundY - kBirdR;
        finish();
        return;
    }

    for (auto& p : mPipes) p.x -= kPipeSpeed * dt;

    if (mPipes.empty()) {
        spawnPipe(worldW + 2.f);
    } else if (mPipes.back().x + kPipeSpacing <= worldW) {
        spawnPipe(mPipes.back().x + kPipeSpacing);
    }

    const float birdX = worldW * 0.26f;
    for (auto& p : mPipes) {
        if (!p.scored && p.x + kPipeW < birdX - kBirdR) {
            p.scored = true;
            ++mScore;
            notifyState();
        }
        if (hitPipe(p)) {
            finish();
            return;
        }
    }

    mPipes.erase(std::remove_if(mPipes.begin(), mPipes.end(),
        [](const Pipe& p) { return p.x + kPipeW < -4.f; }), mPipes.end());

    invalidate();
}

bool FlappyView::onTouchEvent(cdroid::MotionEvent& evt) {
    if (evt.getAction() == cdroid::MotionEvent::ACTION_DOWN) {
        flap();
        return true;
    }
    return true;
}

void FlappyView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const int width = getWidth();
    const int height = getHeight();
    if (width <= 0 || height <= 0) return;
    const double scale = height / static_cast<double>(kWorldH);
    const double worldW = width / scale;
    const double birdX = worldW * 0.26;

    canvas.save();

    // 背景
    canvas.rectangle(0, 0, width, height);
    canvas.set_color(ARGB_BG_CENTER);
    canvas.fill();

    // 星点
    static const double stars[][2] = {
        { 0.10, 0.16 }, { 0.28, 0.10 }, { 0.46, 0.20 }, { 0.66, 0.12 },
        { 0.84, 0.22 }, { 0.18, 0.34 }, { 0.74, 0.36 }, { 0.92, 0.48 },
    };
    canvas.set_color(ARGB_GRID);
    for (const auto& s : stars) {
        canvas.begin_new_path();
        canvas.arc(s[0] * width, s[1] * height, std::max(1.5, scale * 0.35), 0, 2.0 * M_PI);
        canvas.fill();
    }

    // 水管
    const double pipeW = kPipeW * scale;
    const double groundY = kGroundY * scale;
    for (const auto& p : mPipes) {
        const double x = p.x * scale;
        const double gapTop = (p.gapCenter - kPipeGap * 0.5f) * scale;
        const double gapBottom = (p.gapCenter + kPipeGap * 0.5f) * scale;
        auto drawPipeBody = [&](double y, double h) {
            if (h <= 0) return;
            drawRoundRect(canvas, x, y, pipeW, h, scale * 1.2);
            canvas.set_color(ARGB_GREEN);
            canvas.fill_preserve();
            canvas.set_color(ARGB_BORDER_BRIGHT);
            canvas.set_line_width(std::max(1.0, scale * 0.35));
            canvas.stroke();
        };
        drawPipeBody(0, gapTop);
        drawPipeBody(gapBottom, groundY - gapBottom);

        auto drawCap = [&](double y) {
            drawRoundRect(canvas, x - scale * 1.4, y, pipeW + scale * 2.8, scale * 3.2, scale * 1.0);
            canvas.set_color(ARGB_GREEN);
            canvas.fill_preserve();
            canvas.set_color(ARGB_BORDER_BRIGHT);
            canvas.set_line_width(std::max(1.0, scale * 0.35));
            canvas.stroke();
        };
        drawCap(gapTop - scale * 3.2);
        drawCap(gapBottom);
    }

    // 地面
    canvas.rectangle(0, static_cast<int>(groundY), width, height - static_cast<int>(groundY));
    canvas.set_color(ARGB_CELL);
    canvas.fill();
    canvas.set_color(ARGB_GRID);
    canvas.set_line_width(std::max(1.0, scale * 0.5));
    canvas.begin_new_path();
    canvas.move_to(0, groundY);
    canvas.line_to(width, groundY);
    canvas.stroke();

    // 小鸟
    const double cx = birdX * scale;
    const double cy = mBirdY * scale;
    const double r = kBirdR * scale;
    canvas.begin_new_path();
    canvas.arc(cx, cy, r, 0, 2.0 * M_PI);
    canvas.set_color(ARGB_YELLOW);
    canvas.fill_preserve();
    canvas.set_color(ARGB_ORANGE);
    canvas.set_line_width(std::max(1.0, scale * 0.4));
    canvas.stroke();
    // 翅膀
    canvas.begin_new_path();
    canvas.arc(cx - r * 0.35, cy + (mBirdVy < 0 ? -r * 0.15 : r * 0.20),
        r * 0.55, 0, 2.0 * M_PI);
    canvas.set_color(ARGB_ORANGE);
    canvas.fill();
    // 眼睛
    canvas.begin_new_path();
    canvas.arc(cx + r * 0.35, cy - r * 0.30, r * 0.30, 0, 2.0 * M_PI);
    canvas.set_color(ARGB_TEXT);
    canvas.fill();
    canvas.begin_new_path();
    canvas.arc(cx + r * 0.42, cy - r * 0.30, r * 0.14, 0, 2.0 * M_PI);
    canvas.set_color(ARGB_BUTTON_TEXT);
    canvas.fill();
    // 喙
    canvas.begin_new_path();
    canvas.move_to(cx + r * 0.65, cy - r * 0.02);
    canvas.line_to(cx + r * 1.45, cy + r * 0.12);
    canvas.line_to(cx + r * 0.65, cy + r * 0.38);
    canvas.close_path();
    canvas.set_color(ARGB_ORANGE);
    canvas.fill();

    // 分数
    drawText(canvas, std::to_string(mScore), 0, static_cast<int>(scale * 4.0), width,
        static_cast<int>(scale * 12.0), static_cast<int>(scale * 10.0), ARGB_TEXT,
        "@font/bebas", Gravity::CENTER);

    if (mState == STATE_READY) {
        drawText(canvas, "TAP TO START", 0, static_cast<int>(height * 0.30), width,
            static_cast<int>(height * 0.14), static_cast<int>(scale * 8.0), ARGB_CYAN,
            "@font/bebas", Gravity::CENTER);
        drawText(canvas, "点击 / 空格 起飞", 0, static_cast<int>(height * 0.46), width,
            static_cast<int>(height * 0.10), static_cast<int>(scale * 4.5), ARGB_TEXT_MUTED,
            "@font/regular", Gravity::CENTER);
    } else if (mState == STATE_OVER) {
        drawOverlay(canvas, 0, 0, width, height, "GAME OVER", "点击 / 回车 重新开始");
    }

    canvas.restore();
}
