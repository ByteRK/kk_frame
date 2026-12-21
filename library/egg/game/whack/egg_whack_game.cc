/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/whack/egg_whack_game.cc
 * @Description: 打地鼠小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_whack_game.h"
#include "whack_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    const int TICK_MS = 500;
    const int TOTAL_SECONDS = 30;
}

EggGameInfo EggWhackGame::info() {
    EggGameInfo info;
    info.order = 60;
    info.name = "打地鼠";
    info.category = "街机";
    info.desc = "限时敲击冒头地鼠";
    info.hint = "方向键 / 回车敲击";
    info.icon = "WHACK";
    info.accent = egg::style::ARGB_ORANGE;
    return info;
}

EggWhackGame::EggWhackGame() : EggGame() {
    buildUI();
    startTick(TICK_MS);
}

EggWhackGame::~EggWhackGame() {
    stopTick();
}

void EggWhackGame::buildUI() {
    using namespace egg::style;

    mView = new WhackView(0, 0);
    GamePanel panel = createGamePanel("打地鼠", "WHACK-A-MOLE", "得分", "时间",
        "方向键 / WASD 移动锤子\n回车 / 点击地鼠敲击\nESC 返回游戏列表");
    mSubtitle = panel.subtitle;
    mScoreText = panel.scoreValue;
    mTimeText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int score, int seconds) {
        updateState(score, seconds);
    });
    mRestartBtn->setOnClickListener([this](View&) {
        mView->reset();
    });

    updateState(mView->getScore(), mView->getTimeLeft());
}

bool EggWhackGame::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    switch (key) {
    case egg::Key::Up:    mView->moveCursor(0, -1); return true;
    case egg::Key::Down:  mView->moveCursor(0, 1); return true;
    case egg::Key::Left:  mView->moveCursor(-1, 0); return true;
    case egg::Key::Right: mView->moveCursor(1, 0); return true;
    case egg::Key::Confirm:
        if (mView->isGameOver()) mView->reset();
        else mView->hit();
        return true;
    default:
        return false;
    }
}

void EggWhackGame::onTick() {
    mView->step();
    if (mView->isGameOver()) stopTick();
}

void EggWhackGame::updateState(int score, int seconds) {
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mTimeText) mTimeText->setText(std::to_string(seconds));

    if (seconds <= 0) {
        if (mSubtitle) mSubtitle->setText("时间到！按回车重开");
    } else if (score == 0 && seconds == TOTAL_SECONDS) {
        if (mSubtitle) mSubtitle->setText("WHACK-A-MOLE");
        startTick(TICK_MS);
    }
}
