/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/frogger/egg_frogger_game.cc
 * @Description: 青蛙过河小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_frogger_game.h"
#include "frogger_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    const int TICK_MS = 16;
}

EggGameInfo EggFroggerGame::info() {
    EggGameInfo info;
    info.order = 92;
    info.name = "青蛙过河";
    info.category = "街机";
    info.desc = "躲开车流跳上浮木";
    info.hint = "方向键 / 滑动移动";
    info.icon = "FROG";
    info.accent = egg::style::ARGB_GREEN;
    return info;
}

EggFroggerGame::EggFroggerGame() : EggGame() {
    buildUI();
}

EggFroggerGame::~EggFroggerGame() {
    stopTick();
}

void EggFroggerGame::buildUI() {
    using namespace egg::style;

    mView = new FroggerView(0, 0);
    GamePanel panel = createGamePanel("青蛙过河", "FROGGER", "得分", "生命",
        "方向键 / 滑动移动\n点击 / 回车 向上跳\n把 3 只青蛙送到家");
    mSubtitle = panel.subtitle;
    mScoreText = panel.scoreValue;
    mLivesText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root, 420, 420), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int score, int lives, int homes, int result) {
        updateState(score, lives, homes, result);
    });
    mRestartBtn->setOnClickListener([this](View&) { mView->reset(); });

    updateState(mView->getScore(), mView->getLives(), mView->getHomes(), mView->getResult());
}

bool EggFroggerGame::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    switch (key) {
    case egg::Key::Up:    mView->move(0, -1); return true;
    case egg::Key::Down:  mView->move(0, 1); return true;
    case egg::Key::Left:  mView->move(-1, 0); return true;
    case egg::Key::Right: mView->move(1, 0); return true;
    case egg::Key::Confirm:
        if (mView->isGameOver()) mView->reset();
        else mView->move(0, -1);
        return true;
    default:
        return false;
    }
}

void EggFroggerGame::onTick() {
    mView->step(TICK_MS);
    if (mView->isGameOver()) stopTick();
}

void EggFroggerGame::updateState(int score, int lives, int homes, int result) {
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mLivesText) mLivesText->setText(std::to_string(lives));

    if (mSubtitle) {
        if (result == 1) mSubtitle->setText("全部到家！点击重开");
        else if (result == 2) mSubtitle->setText("游戏结束！点击重开");
        else mSubtitle->setText("已到家 " + std::to_string(homes) + "/3");
    }

    if (result != 0) stopTick();
    else if (!isTickRunning()) startTick(TICK_MS);
}
