/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/snake/egg_snake_game.cc
 * @Description: 贪吃蛇小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_snake_game.h"
#include "snake_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

#include <algorithm>

namespace {
    int sBestScore = 0;
    const int BASE_INTERVAL = 150;
    const int MIN_INTERVAL = 70;
}

EggGameInfo EggSnakeGame::info() {
    EggGameInfo info;
    info.order = 20;
    info.name = "贪吃蛇";
    info.category = "街机";
    info.desc = "吃豆变长，别撞墙";
    info.hint = "方向键 / WASD 转向";
    info.icon = "SNAKE";
    info.accent = egg::style::ARGB_GREEN;
    return info;
}

EggSnakeGame::EggSnakeGame() : EggGame() {
    buildUI();
    startTick(BASE_INTERVAL);
}

EggSnakeGame::~EggSnakeGame() {
    stopTick();
}

void EggSnakeGame::buildUI() {
    using namespace egg::style;

    mView = new SnakeView(0, 0);
    GamePanel panel = createGamePanel("贪吃蛇", "SNAKE", "得分", "最高",
        "方向键 / WASD 转向\n点击棋盘滑动也可转向\nESC 返回游戏列表");
    mSubtitle = panel.subtitle;
    mScoreText = panel.scoreValue;
    mBestText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnScoreChange([this](int score) {
        updateScore(score);
    });
    mRestartBtn->setOnClickListener([this](View&) {
        if (mSubtitle) mSubtitle->setText("SNAKE");
        mView->reset();
    });

    updateScore(mView->getScore());
}

bool EggSnakeGame::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    switch (key) {
    case egg::Key::Up:    mView->turn(SnakeView::DIR_UP); return true;
    case egg::Key::Down:  mView->turn(SnakeView::DIR_DOWN); return true;
    case egg::Key::Left:  mView->turn(SnakeView::DIR_LEFT); return true;
    case egg::Key::Right: mView->turn(SnakeView::DIR_RIGHT); return true;
    case egg::Key::Confirm:
        if (mView->isGameOver()) {
            if (mSubtitle) mSubtitle->setText("SNAKE");
            mView->reset();
            return true;
        }
        return false;
    default:
        return false;
    }
}

void EggSnakeGame::onTick() {
    mView->step();
    if (mView->isGameOver()) {
        if (mSubtitle) mSubtitle->setText("撞墙了！按回车重开");
        stopTick();
        return;
    }
    const int interval = std::max(MIN_INTERVAL, BASE_INTERVAL - mView->getScore());
    if (interval != mTickMs) {
        mTickMs = interval;
        startTick(interval);
    }
}

void EggSnakeGame::updateScore(int score) {
    if (score > sBestScore) sBestScore = score;
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mBestText) mBestText->setText(std::to_string(sBestScore));
    if (score == 0) {
        if (mSubtitle) mSubtitle->setText("SNAKE");
        mTickMs = BASE_INTERVAL;
        startTick(BASE_INTERVAL);
    }
}
