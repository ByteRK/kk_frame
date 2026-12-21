/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/memory/egg_memory_game.cc
 * @Description: 记忆翻牌小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_memory_game.h"
#include "memory_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    const int TICK_MS = 100;
}

EggGameInfo EggMemoryGame::info() {
    EggGameInfo info;
    info.order = 70;
    info.name = "记忆翻牌";
    info.category = "益智";
    info.desc = "翻开卡片配对消除";
    info.hint = "点击卡片翻牌";
    info.icon = "PAIR";
    info.accent = egg::style::ARGB_BLUE;
    return info;
}

EggMemoryGame::EggMemoryGame() : EggGame() {
    buildUI();
    startTick(TICK_MS);
}

EggMemoryGame::~EggMemoryGame() {
    stopTick();
}

void EggMemoryGame::buildUI() {
    using namespace egg::style;

    mView = new MemoryView(0, 0);
    GamePanel panel = createGamePanel("记忆翻牌", "MEMORY MATCH", "步数", "配对",
        "点击卡片翻牌 / 方向键移动\n记住图案，翻出全部配对");
    mSubtitle = panel.subtitle;
    mMovesText = panel.scoreValue;
    mPairsText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int moves, int matched) {
        updateState(moves, matched);
    });
    mRestartBtn->setOnClickListener([this](View&) {
        mView->reset();
    });

    updateState(mView->getMoves(), mView->getMatchedPairs());
}

bool EggMemoryGame::onKeyEvent(cdroid::KeyEvent& evt) {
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

void EggMemoryGame::onTick() {
    mView->step(TICK_MS);
    if (mView->isGameOver()) stopTick();
}

void EggMemoryGame::updateState(int moves, int matched) {
    if (mMovesText) mMovesText->setText(std::to_string(moves));
    if (mPairsText) mPairsText->setText(std::to_string(matched));

    if (moves == 0 && matched == 0) {
        if (mSubtitle) mSubtitle->setText("MEMORY MATCH");
        startTick(TICK_MS);
    } else if (matched == 8) {
        if (mSubtitle) mSubtitle->setText("全部配对成功！");
    }
}
