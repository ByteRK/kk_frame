/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/dino/egg_dino_game.cc
 * @Description: 恐龙快跑小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_dino_game.h"
#include "dino_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    const int TICK_MS = 16;
    int sBestScore = 0;
}

EggGameInfo EggDinoGame::info() {
    EggGameInfo info;
    info.order = 102;
    info.name = "恐龙快跑";
    info.category = "街机";
    info.desc = "跳过仙人掌不断前进";
    info.hint = "点击 / 空格 跳跃";
    info.icon = "DINO";
    info.accent = egg::style::ARGB_GREEN;
    return info;
}

EggDinoGame::EggDinoGame() : EggGame() {
    buildUI();
}

EggDinoGame::~EggDinoGame() {
    stopTick();
}

void EggDinoGame::buildUI() {
    using namespace egg::style;

    mView = new DinoView(0, 0);
    GamePanel panel = createGamePanel("恐龙快跑", "DINO RUN", "得分", "最高",
        "点击屏幕 / 空格 跳跃\n跳过迎面而来的仙人掌\nESC 返回游戏列表");
    mSubtitle = panel.subtitle;
    mScoreText = panel.scoreValue;
    mBestText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root, 520, 400), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int score, int gameOver) {
        updateState(score, gameOver);
    });
    mRestartBtn->setOnClickListener([this](View&) { mView->reset(); });

    updateState(mView->getScore(), mView->isGameOver() ? 1 : 0);
}

bool EggDinoGame::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    if (key == egg::Key::Confirm || key == egg::Key::Up) {
        if (mView->isGameOver()) mView->reset();
        else mView->jump();
        return true;
    }
    return false;
}

void EggDinoGame::onTick() {
    mView->step(TICK_MS);
    if (mView->isGameOver()) stopTick();
}

void EggDinoGame::updateState(int score, int gameOver) {
    if (score > sBestScore) sBestScore = score;
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mBestText) mBestText->setText(std::to_string(sBestScore));
    if (mSubtitle) mSubtitle->setText(gameOver ? "撞到仙人掌了！点击重开" : "DINO RUN");

    if (gameOver) stopTick();
    else if (!isTickRunning()) startTick(TICK_MS);
}
