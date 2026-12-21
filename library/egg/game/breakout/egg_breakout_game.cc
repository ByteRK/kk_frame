/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/breakout/egg_breakout_game.cc
 * @Description: 打砖块小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_breakout_game.h"
#include "breakout_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

EggGameInfo EggBreakoutGame::info() {
    EggGameInfo info;
    info.order = 30;
    info.name = "打砖块";
    info.category = "街机";
    info.desc = "弹球击碎砖块";
    info.hint = "← → / A D 移动挡板";
    info.icon = "BREAK";
    info.accent = egg::style::ARGB_CYAN;
    return info;
}

EggBreakoutGame::EggBreakoutGame() : EggGame() {
    buildUI();
    startTick(16);
}

EggBreakoutGame::~EggBreakoutGame() {
    stopTick();
}

void EggBreakoutGame::buildUI() {
    using namespace egg::style;

    mView = new BreakoutView(0, 0);
    GamePanel panel = createGamePanel("打砖块", "BREAKOUT", "得分", "生命",
        "← → / A D 移动挡板\n拖动棋盘也可移动挡板\nESC 返回游戏列表");
    mSubtitle = panel.subtitle;
    mScoreText = panel.scoreValue;
    mLivesText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int score, int lives) {
        updateState(score, lives);
    });
    mRestartBtn->setOnClickListener([this](View&) {
        mLeftDown = false;
        mRightDown = false;
        mView->setMoveDir(0);
        mView->reset();
    });

    updateState(mView->getScore(), mView->getLives());
}

bool EggBreakoutGame::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromCode(evt.getKeyCode());
    const int action = evt.getAction();

    if (key == egg::Key::Left || key == egg::Key::Right) {
        if (action != cdroid::KeyEvent::ACTION_DOWN && action != cdroid::KeyEvent::ACTION_UP)
            return true;
        if (key == egg::Key::Left) mLeftDown = (action == cdroid::KeyEvent::ACTION_DOWN);
        else mRightDown = (action == cdroid::KeyEvent::ACTION_DOWN);
        mView->setMoveDir((mRightDown ? 1 : 0) - (mLeftDown ? 1 : 0));
        return true;
    }

    if (action == cdroid::KeyEvent::ACTION_DOWN && key == egg::Key::Confirm
        && mView->isGameOver()) {
        mLeftDown = false;
        mRightDown = false;
        mView->setMoveDir(0);
        mView->reset();
        return true;
    }
    return false;
}

void EggBreakoutGame::onTick() {
    mView->step();
    if (mView->isGameOver()) stopTick();
}

void EggBreakoutGame::updateState(int score, int lives) {
    if (mSubtitle && lives == 0) mSubtitle->setText("游戏结束了！按回车重开");
    else if (mSubtitle && score == 0 && lives == 3) mSubtitle->setText("BREAKOUT");
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mLivesText) mLivesText->setText(std::to_string(lives));
    if (score == 0 && lives == 3) startTick(16);
}
