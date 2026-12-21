/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/stack/egg_stack_game.cc
 * @Description: 叠方块小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_stack_game.h"
#include "stack_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    const int TICK_MS = 16;
    int sBestScore = 0;
}

EggGameInfo EggStackGame::info() {
    EggGameInfo info;
    info.order = 98;
    info.name = "叠方块";
    info.category = "街机";
    info.desc = "看准时机叠高塔";
    info.hint = "点击 / 空格 落下方块";
    info.icon = "STACK";
    info.accent = egg::style::ARGB_PURPLE;
    return info;
}

EggStackGame::EggStackGame() : EggGame() {
    buildUI();
}

EggStackGame::~EggStackGame() {
    stopTick();
}

void EggStackGame::buildUI() {
    using namespace egg::style;

    mView = new StackView(0, 0);
    GamePanel panel = createGamePanel("叠方块", "STACK", "得分", "最高",
        "点击屏幕 / 空格 落下方块\n重叠越多，塔叠得越高\nESC 返回游戏列表");
    mSubtitle = panel.subtitle;
    mScoreText = panel.scoreValue;
    mBestText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root, 260, 420), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int score, int gameOver) {
        updateState(score, gameOver);
    });
    mRestartBtn->setOnClickListener([this](View&) { mView->reset(); });

    updateState(mView->getScore(), mView->isGameOver() ? 1 : 0);
}

bool EggStackGame::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    if (key == egg::Key::Confirm) {
        if (mView->isGameOver()) mView->reset();
        else mView->dropBlock();
        return true;
    }
    return false;
}

void EggStackGame::onTick() {
    mView->step(TICK_MS);
    if (mView->isGameOver()) stopTick();
}

void EggStackGame::updateState(int score, int gameOver) {
    if (score > sBestScore) sBestScore = score;
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mBestText) mBestText->setText(std::to_string(sBestScore));
    if (mSubtitle) mSubtitle->setText(gameOver ? "没对准！点击重开" : "STACK");

    if (gameOver) stopTick();
    else if (!isTickRunning()) startTick(TICK_MS);
}
