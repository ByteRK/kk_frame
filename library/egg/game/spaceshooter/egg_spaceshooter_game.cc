/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/spaceshooter/egg_spaceshooter_game.cc
 * @Description: 打飞机小游戏（太空侵略者风格）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_spaceshooter_game.h"
#include "spaceshooter_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    const int TICK_MS = 16;
}

EggGameInfo EggSpaceShooterGame::info() {
    EggGameInfo info;
    info.order = 90;
    info.name = "打飞机";
    info.category = "街机";
    info.desc = "击落来袭的外星舰队";
    info.hint = "方向键移动 · 空格射击";
    info.icon = "INVADE";
    info.accent = egg::style::ARGB_CYAN;
    return info;
}

EggSpaceShooterGame::EggSpaceShooterGame() : EggGame() {
    buildUI();
}

EggSpaceShooterGame::~EggSpaceShooterGame() {
    stopTick();
}

void EggSpaceShooterGame::buildUI() {
    using namespace egg::style;

    mView = new SpaceShooterView(0, 0);
    GamePanel panel = createGamePanel("打飞机", "SPACE INVADERS", "得分", "生命",
        "← → / A D 移动飞船\n空格 / 回车 发射子弹\n触摸左右拖动，轻点射击");
    mSubtitle = panel.subtitle;
    mScoreText = panel.scoreValue;
    mLivesText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root, 520, 400), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int score, int lives, int gameOver) {
        updateState(score, lives, gameOver);
    });
    mRestartBtn->setOnClickListener([this](View&) {
        mLeftDown = false;
        mRightDown = false;
        mView->setMoveDir(0);
        mView->reset();
    });

    updateState(mView->getScore(), mView->getLives(), mView->isGameOver() ? 1 : 0);
}

bool EggSpaceShooterGame::onKeyEvent(cdroid::KeyEvent& evt) {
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

    if (action == cdroid::KeyEvent::ACTION_DOWN && key == egg::Key::Confirm) {
        if (mView->isGameOver()) {
            mLeftDown = false;
            mRightDown = false;
            mView->setMoveDir(0);
            mView->reset();
        } else {
            mView->fire();
        }
        return true;
    }
    return false;
}

void EggSpaceShooterGame::onTick() {
    mView->step(TICK_MS);
    if (mView->isGameOver()) stopTick();
}

void EggSpaceShooterGame::updateState(int score, int lives, int gameOver) {
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mLivesText) mLivesText->setText(std::to_string(lives));

    if (mSubtitle) {
        if (gameOver) mSubtitle->setText("游戏结束！点击重开");
        else if (mView->getWave() > 1) mSubtitle->setText("第 " + std::to_string(mView->getWave()) + " 波");
        else mSubtitle->setText("SPACE INVADERS");
    }

    if (gameOver) stopTick();
    else if (!isTickRunning()) startTick(TICK_MS);
}
