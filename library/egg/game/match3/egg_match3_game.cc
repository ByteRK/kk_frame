/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/match3/egg_match3_game.cc
 * @Description: 三消小游戏（60 秒限时消除）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_match3_game.h"
#include "match3_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    const int TICK_MS = 1000;
}

EggGameInfo EggMatch3Game::info() {
    EggGameInfo info;
    info.order = 86;
    info.name = "三消";
    info.category = "益智";
    info.desc = "交换宝石三连消除";
    info.hint = "点击 / 滑动交换宝石";
    info.icon = "MATCH";
    info.accent = egg::style::ARGB_PINK;
    return info;
}

EggMatch3Game::EggMatch3Game() : EggGame() {
    buildUI();
}

EggMatch3Game::~EggMatch3Game() {
    stopTick();
}

void EggMatch3Game::buildUI() {
    using namespace egg::style;

    mView = new Match3View(0, 0);
    GamePanel panel = createGamePanel("三消", "MATCH 3", "得分", "时间",
        "方向键移动 回车选择/交换\n点击或滑动相邻宝石交换\nESC 返回游戏列表");
    mSubtitle = panel.subtitle;
    mScoreText = panel.scoreValue;
    mTimeText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root, 420, 420), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int score, int timeLeft, int gameOver) {
        updateState(score, timeLeft, gameOver);
    });
    mRestartBtn->setOnClickListener([this](View&) {
        mView->reset();
    });

    updateState(mView->getScore(), mView->getTimeLeft(), mView->isGameOver() ? 1 : 0);
}

bool EggMatch3Game::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    switch (key) {
    case egg::Key::Up:    mView->moveCursor(0, -1); return true;
    case egg::Key::Down:  mView->moveCursor(0, 1); return true;
    case egg::Key::Left:  mView->moveCursor(-1, 0); return true;
    case egg::Key::Right: mView->moveCursor(1, 0); return true;
    case egg::Key::Confirm:
        if (mView->isGameOver()) mView->reset();
        else mView->confirm();
        return true;
    default:
        return false;
    }
}

void EggMatch3Game::onTick() {
    mView->tickSecond();
    if (mView->isGameOver()) stopTick();
}

void EggMatch3Game::updateState(int score, int timeLeft, int gameOver) {
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mTimeText) mTimeText->setText(std::to_string(timeLeft));

    if (mSubtitle) {
        if (gameOver) mSubtitle->setText("时间到！按回车重开");
        else mSubtitle->setText("MATCH 3");
    }

    if (gameOver) stopTick();
    else if (!isTickRunning()) startTick(TICK_MS);
}
