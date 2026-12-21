/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/src/egg_game.cc
 * @Description: 彩蛋小游戏基类（内置周期定时器）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_game.h"

EggGame::EggGame() : cdroid::RelativeLayout(0, 0) {
    setBackground(nullptr);
    mTickRunnable = [this]() {
        handleTick();
    };
}

EggGame::EggGame(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : cdroid::RelativeLayout(ctx, attrs) {
    setBackground(nullptr);
    mTickRunnable = [this]() {
        handleTick();
    };
}

EggGame::~EggGame() {
    stopTick();
}

bool EggGame::onKeyEvent(cdroid::KeyEvent& evt) {
    (void)evt;
    return false;
}

void EggGame::onAttachedToWindow() {
    cdroid::RelativeLayout::onAttachedToWindow();
    if (mTickRunning) scheduleTick();
}

void EggGame::onDetachedFromWindow() {
    removeCallbacks(mTickRunnable);
    cdroid::RelativeLayout::onDetachedFromWindow();
}

void EggGame::startTick(int intervalMs) {
    if (intervalMs <= 0) return;
    mTickInterval = intervalMs;
    mTickRunning = true;
    ++mTickGen;
    if (isAttachedToWindow()) scheduleTick();
}

void EggGame::stopTick() {
    mTickRunning = false;
    ++mTickGen;
    removeCallbacks(mTickRunnable);
}

void EggGame::scheduleTick() {
    if (!mTickRunning || mTickInterval <= 0) return;
    removeCallbacks(mTickRunnable);
    postDelayed(mTickRunnable, mTickInterval);
}

void EggGame::handleTick() {
    if (!mTickRunning) return;
    const int gen = mTickGen;
    onTick();
    if (mTickRunning && mTickGen == gen) {
        postDelayed(mTickRunnable, mTickInterval);
    }
}
