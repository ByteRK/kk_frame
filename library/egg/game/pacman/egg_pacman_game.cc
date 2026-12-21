/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/pacman/egg_pacman_game.cc
 * @Description: 吃豆人小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_pacman_game.h"
#include "pacman_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    const int TICK_MS = 16;
}

EggGameInfo EggPacmanGame::info() {
    EggGameInfo info;
    info.order = 94;
    info.name = "吃豆人";
    info.category = "街机";
    info.desc = "吃掉豆子躲避幽灵";
    info.hint = "方向键 / 滑动移动";
    info.icon = "PACMAN";
    info.accent = egg::style::ARGB_YELLOW;
    return info;
}

EggPacmanGame::EggPacmanGame() : EggGame() {
    buildUI();
}

EggPacmanGame::~EggPacmanGame() {
    stopTick();
}

void EggPacmanGame::buildUI() {
    using namespace egg::style;

    mView = new PacmanView(0, 0);
    GamePanel panel = createGamePanel("吃豆人", "PAC-MAN", "得分", "生命",
        "方向键 / WASD 移动\n触摸滑动也可转向\n吃光豆子过关，能量豆可反吃幽灵");
    mSubtitle = panel.subtitle;
    mScoreText = panel.scoreValue;
    mLivesText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root, 420, 420), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int score, int lives, int result) {
        updateState(score, lives, result);
    });
    mRestartBtn->setOnClickListener([this](View&) { mView->reset(); });

    updateState(mView->getScore(), mView->getLives(), mView->getResult());
}

bool EggPacmanGame::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    switch (key) {
    case egg::Key::Up:    mView->setDir(PacmanView::DIR_UP); return true;
    case egg::Key::Down:  mView->setDir(PacmanView::DIR_DOWN); return true;
    case egg::Key::Left:  mView->setDir(PacmanView::DIR_LEFT); return true;
    case egg::Key::Right: mView->setDir(PacmanView::DIR_RIGHT); return true;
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

void EggPacmanGame::onTick() {
    mView->step(TICK_MS);
    if (mView->isGameOver()) stopTick();
}

void EggPacmanGame::updateState(int score, int lives, int result) {
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mLivesText) mLivesText->setText(std::to_string(lives));

    if (mSubtitle) {
        if (result == 1) mSubtitle->setText("全部吃光，胜利！");
        else if (result == 2) mSubtitle->setText("被幽灵抓住了！");
        else mSubtitle->setText("PAC-MAN");
    }

    if (result != 0) stopTick();
    else if (!isTickRunning()) startTick(TICK_MS);
}
