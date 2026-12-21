/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/flappy/egg_flappy_game.cc
 * @Description: 像素小鸟小游戏（点击拍翅穿越水管）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_flappy_game.h"
#include "flappy_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    int sBestScore = 0;
    const int TICK_MS = 16;
}

EggGameInfo EggFlappyGame::info() {
    EggGameInfo info;
    info.order = 45;
    info.name = "像素小鸟";
    info.category = "街机";
    info.desc = "点击拍翅穿越水管";
    info.hint = "点击 / 空格 拍翅";
    info.icon = "FLAPPY";
    info.accent = egg::style::ARGB_YELLOW;
    return info;
}

EggFlappyGame::EggFlappyGame() : EggGame() {
    buildUI();
}

EggFlappyGame::~EggFlappyGame() {
    stopTick();
}

void EggFlappyGame::buildUI() {
    using namespace egg::style;

    mView = new FlappyView(0, 0);
    GamePanel panel = createGamePanel("像素小鸟", "FLAPPY BIRD", "得分", "最高",
        "点击屏幕 / 空格 拍翅\n撞到水管或地面会失败\nESC 返回游戏列表");
    mSubtitle = panel.subtitle;
    mScoreText = panel.scoreValue;
    mBestText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root, 520, 400), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int score, int state) {
        updateState(score, state);
    });
    mRestartBtn->setOnClickListener([this](View&) {
        mView->reset();
    });

    updateState(0, FlappyView::STATE_READY);
}

bool EggFlappyGame::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    if (key == egg::Key::Confirm) {
        mView->flap();
        return true;
    }
    return false;
}

void EggFlappyGame::onTick() {
    mView->step(TICK_MS);
    if (mView->isGameOver()) stopTick();
}

void EggFlappyGame::updateState(int score, int state) {
    if (score > sBestScore) sBestScore = score;
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mBestText) mBestText->setText(std::to_string(sBestScore));

    if (mSubtitle) {
        if (state == FlappyView::STATE_READY) mSubtitle->setText("点击 / 空格 起飞");
        else if (state == FlappyView::STATE_PLAYING) mSubtitle->setText("FLAPPY BIRD");
        else mSubtitle->setText("撞机了！点击重开");
    }

    if (state == FlappyView::STATE_READY) {
        if (!isTickRunning()) startTick(TICK_MS);
    } else if (state == FlappyView::STATE_OVER) {
        stopTick();
    }
}
