/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/stack/stack_view.cc
 * @Description: 叠方块游戏控件（看准时机落下方块叠高塔）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "stack_view.h"
#include "egg_style.h"

#include <algorithm>
#include <cmath>

DECLARE_WIDGET(StackView);

namespace {

    const float WORLD_W = 260.f;
    const float WORLD_H = 420.f;
    const float BLOCK_H = 26.f;
    const float BASE_W = 150.f;
    const float BASE_TOP = 340.f;
    const int   COLOR_COUNT = 6;

    const uint32_t kColors[COLOR_COUNT] = {
        egg::style::ARGB_CYAN, egg::style::ARGB_PINK, egg::style::ARGB_YELLOW,
        egg::style::ARGB_GREEN, egg::style::ARGB_ORANGE, egg::style::ARGB_PURPLE,
    };

} // namespace

StackView::StackView(int w, int h) : View(w, h) {
    reset();
}

StackView::StackView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

StackView::~StackView() { }

void StackView::notifyState() {
    if (mOnStateChange) mOnStateChange(mScore, mGameOver ? 1 : 0);
}

void StackView::spawnMoving() {
    const Block& top = mBlocks.back();
    mMovingW = top.w;
    mMovingY = top.y - BLOCK_H;
    mMovingX = (mMovingDir > 0.f) ? 0.f : (WORLD_W - mMovingW);
}

void StackView::reset() {
    mBlocks.clear();
    Block base;
    base.w = BASE_W;
    base.x = (WORLD_W - BASE_W) * 0.5f;
    base.y = BASE_TOP;
    base.color = 0;
    mBlocks.push_back(base);

    mScore = 0;
    mGameOver = false;
    mScroll = 0.f;
    mMovingDir = 1.f;
    mMovingColor = 1;
    spawnMoving();
    notifyState();
    invalidate();
}

void StackView::dropBlock() {
    if (mGameOver) return;
    const Block& lower = mBlocks.back();
    const float left = std::max(mMovingX, lower.x);
    const float right = std::min(mMovingX + mMovingW, lower.x + lower.w);
    const float overlap = right - left;
    if (overlap <= 0.f) {
        mGameOver = true;
        notifyState();
        invalidate();
        return;
    }

    Block placed;
    placed.y = mMovingY;
    placed.color = mMovingColor;
    if (std::fabs(mMovingX - lower.x) <= 3.5f) {
        // 完美对齐：保留完整宽度
        placed.x = lower.x;
        placed.w = lower.w;
    } else {
        placed.x = left;
        placed.w = overlap;
    }
    mBlocks.push_back(placed);
    ++mScore;

    mMovingDir = -mMovingDir;
    mMovingColor = (mMovingColor + 1) % COLOR_COUNT;
    spawnMoving();
    notifyState();
    invalidate();
}

void StackView::step(int deltaMs) {
    if (mGameOver) return;
    const float dt = std::min(0.05f, std::max(0, deltaMs) / 1000.f);
    if (dt <= 0.f) return;

    const float speed = std::min(300.f, 160.f + mScore * 6.f);
    mMovingX += mMovingDir * speed * dt;
    if (mMovingX <= 0.f) {
        mMovingX = 0.f;
        mMovingDir = 1.f;
    } else if (mMovingX + mMovingW >= WORLD_W) {
        mMovingX = WORLD_W - mMovingW;
        mMovingDir = -1.f;
    }

    const float targetScroll = std::max(0.f, 150.f - mMovingY);
    const float diff = targetScroll - mScroll;
    const float stepScroll = std::max(1.f, std::fabs(diff) * std::min(1.f, dt * 12.f));
    if (std::fabs(diff) <= stepScroll) mScroll = targetScroll;
    else mScroll += (diff > 0.f ? stepScroll : -stepScroll);
    invalidate();
}

bool StackView::onTouchEvent(cdroid::MotionEvent& evt) {
    if (evt.getAction() != cdroid::MotionEvent::ACTION_DOWN) return true;
    if (mGameOver) reset();
    else dropBlock();
    return true;
}

void StackView::onDraw(cdroid::Canvas& canvas) {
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

    for (const auto& b : mBlocks) {
        const double y = b.y + mScroll;
        if (y > WORLD_H + 10.0 || y + BLOCK_H < -10.0) continue;
        drawRoundRect(canvas, b.x, y, b.w, BLOCK_H - 2.0, 4.0);
        canvas.set_color(kColors[b.color % COLOR_COUNT]);
        canvas.fill_preserve();
        canvas.set_color(ARGB_BUTTON_TEXT);
        canvas.set_line_width(1.2);
        canvas.stroke();
    }

    // 移动中的方块
    {
        const double y = mMovingY + mScroll;
        drawRoundRect(canvas, mMovingX, y, mMovingW, BLOCK_H - 2.0, 4.0);
        canvas.set_color(kColors[mMovingColor % COLOR_COUNT]);
        canvas.fill_preserve();
        canvas.set_color(ARGB_TEXT);
        canvas.set_line_width(2.0);
        canvas.stroke();
    }

    if (mGameOver) {
        drawOverlay(canvas, 0, 0, WORLD_W, WORLD_H, "GAME OVER", "点击 / 回车 重新开始");
    }

    canvas.restore();
}
