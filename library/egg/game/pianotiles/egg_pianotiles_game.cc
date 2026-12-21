/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/pianotiles/egg_pianotiles_game.cc
 * @Description: 别踩白块小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_pianotiles_game.h"
#include "pianotiles_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    const int TICK_MS = 16;
    int sBestScore = 0;
}

EggGameInfo EggPianoTilesGame::info() {
    EggGameInfo info;
    info.order = 100;
    info.name = "别踩白块";
    info.category = "街机";
    info.desc = "看准节拍快速点击";
    info.hint = "点击方块 · 空格敲击";
    info.icon = "TILES";
    info.accent = egg::style::ARGB_CYAN;
    return info;
}

EggPianoTilesGame::EggPianoTilesGame() : EggGame() {
    buildUI();
}

EggPianoTilesGame::~EggPianoTilesGame() {
    stopTick();
}

void EggPianoTilesGame::buildUI() {
    using namespace egg::style;

    mView = new PianoTilesView(0, 0);
    GamePanel panel = createGamePanel("别踩白块", "PIANO TILES", "得分", "最高",
        "点击落下的方块\n← → 选列 空格敲击\n方块落地即失败");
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

bool EggPianoTilesGame::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    switch (key) {
    case egg::Key::Left:
        mView->moveCursor(-1);
        return true;
    case egg::Key::Right:
        mView->moveCursor(1);
        return true;
    case egg::Key::Confirm:
        if (mView->isGameOver()) mView->reset();
        else mView->confirm();
        return true;
    default:
        return false;
    }
}

void EggPianoTilesGame::onTick() {
    mView->step(TICK_MS);
    if (mView->isGameOver()) stopTick();
}

void EggPianoTilesGame::updateState(int score, int gameOver) {
    if (score > sBestScore) sBestScore = score;
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mBestText) mBestText->setText(std::to_string(sBestScore));
    if (mSubtitle) mSubtitle->setText(gameOver ? "方块落地了！点击重开" : "PIANO TILES");

    if (gameOver) stopTick();
    else if (!isTickRunning()) startTick(TICK_MS);
}
