/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/tetris/egg_tetris_game.cc
 * @Description: 俄罗斯方块小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_tetris_game.h"
#include "tetris_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

#include <algorithm>

namespace {
    const int BASE_INTERVAL = 520;
    const int MIN_INTERVAL = 120;
}

EggGameInfo EggTetrisGame::info() {
    EggGameInfo info;
    info.order = 40;
    info.name = "俄罗斯方块";
    info.category = "街机";
    info.desc = "下落堆叠，消除整行";
    info.hint = "方向键 / WASD 操作";
    info.icon = "TETRIS";
    info.accent = egg::style::ARGB_PURPLE;
    return info;
}

EggTetrisGame::EggTetrisGame() : EggGame() {
    buildUI();
    startTick(BASE_INTERVAL);
}

EggTetrisGame::~EggTetrisGame() {
    stopTick();
}

void EggTetrisGame::buildUI() {
    using namespace egg::style;

    mView = new TetrisView(0, 0);
    GamePanel panel = createGamePanel("俄罗斯方块", "TETRIS", "得分", "消行",
        "← → / A D 移动方块\n↑ / W 旋转    ↓ / S 加速下落\nESC 返回游戏列表");
    mSubtitle = panel.subtitle;
    mScoreText = panel.scoreValue;
    mLinesText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root, 240, 420), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int score, int lines) {
        updateState(score, lines);
    });
    mRestartBtn->setOnClickListener([this](View&) {
        if (mSubtitle) mSubtitle->setText("TETRIS");
        mView->reset();
    });

    updateState(mView->getScore(), mView->getLines());
}

bool EggTetrisGame::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    switch (key) {
    case egg::Key::Left:  mView->moveLeft(); return true;
    case egg::Key::Right: mView->moveRight(); return true;
    case egg::Key::Up:    mView->rotate(); return true;
    case egg::Key::Down:  mView->softDrop(); return true;
    case egg::Key::Confirm:
        if (mView->isGameOver()) {
            if (mSubtitle) mSubtitle->setText("TETRIS");
            mView->reset();
            return true;
        }
        return false;
    default:
        return false;
    }
}

void EggTetrisGame::onTick() {
    mView->step();
    if (mView->isGameOver()) {
        if (mSubtitle) mSubtitle->setText("游戏结束，按回车重开");
        stopTick();
        return;
    }
    const int interval = std::max(MIN_INTERVAL, BASE_INTERVAL - mView->getLines() * 25);
    if (interval != mTickMs) {
        mTickMs = interval;
        startTick(interval);
    }
}

void EggTetrisGame::updateState(int score, int lines) {
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mLinesText) mLinesText->setText(std::to_string(lines));
    if (score == 0 && lines == 0) {
        if (mSubtitle) mSubtitle->setText("TETRIS");
        mTickMs = BASE_INTERVAL;
        startTick(BASE_INTERVAL);
    }
}
