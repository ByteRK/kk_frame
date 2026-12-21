/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/racer/egg_racer_game.cc
 * @Description: 赛车躲避小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_racer_game.h"
#include "racer_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    const int TICK_MS = 16;
    int sBestScore = 0;
}

EggGameInfo EggRacerGame::info() {
    EggGameInfo info;
    info.order = 96;
    info.name = "赛车躲避";
    info.category = "街机";
    info.desc = "切换车道躲避车辆";
    info.hint = "← → / 点击左右变道";
    info.icon = "RACER";
    info.accent = egg::style::ARGB_ORANGE;
    return info;
}

EggRacerGame::EggRacerGame() : EggGame() {
    buildUI();
}

EggRacerGame::~EggRacerGame() {
    stopTick();
}

void EggRacerGame::buildUI() {
    using namespace egg::style;

    mView = new RacerView(0, 0);
    GamePanel panel = createGamePanel("赛车躲避", "LANE RACER", "得分", "最高",
        "← → / A D 切换车道\n触摸左右滑动或点击变道\nESC 返回游戏列表");
    mSubtitle = panel.subtitle;
    mScoreText = panel.scoreValue;
    mBestText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root, 320, 420), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int score, int gameOver) {
        updateState(score, gameOver);
    });
    mRestartBtn->setOnClickListener([this](View&) { mView->reset(); });

    updateState(mView->getScore(), mView->isGameOver() ? 1 : 0);
}

bool EggRacerGame::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    switch (key) {
    case egg::Key::Left:
        mView->changeLane(-1);
        return true;
    case egg::Key::Right:
        mView->changeLane(1);
        return true;
    case egg::Key::Confirm:
        if (mView->isGameOver()) {
            mView->reset();
            return true;
        }
        return false;
    default:
        return false;
    }
}

void EggRacerGame::onTick() {
    mView->step(TICK_MS);
    if (mView->isGameOver()) stopTick();
}

void EggRacerGame::updateState(int score, int gameOver) {
    if (score > sBestScore) sBestScore = score;
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mBestText) mBestText->setText(std::to_string(sBestScore));
    if (mSubtitle) mSubtitle->setText(gameOver ? "撞车了！点击重开" : "LANE RACER");

    if (gameOver) stopTick();
    else if (!isTickRunning()) startTick(TICK_MS);
}
