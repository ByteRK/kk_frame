/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/slider/egg_slider_game.cc
 * @Description: 数字华容道小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_slider_game.h"
#include "slider_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    const int TICK_MS = 1000;
}

EggGameInfo EggSliderGame::info() {
    EggGameInfo info;
    info.order = 84;
    info.name = "数字华容道";
    info.category = "益智";
    info.desc = "滑动数字拼回顺序";
    info.hint = "方向键移动方块";
    info.icon = "SLIDE";
    info.accent = egg::style::ARGB_CYAN;
    return info;
}

EggSliderGame::EggSliderGame() : EggGame() {
    buildUI();
}

EggSliderGame::~EggSliderGame() {
    stopTick();
}

void EggSliderGame::buildUI() {
    using namespace egg::style;

    mView = new SliderView(0, 0);
    GamePanel panel = createGamePanel("数字华容道", "SLIDE PUZZLE", "步数", "用时",
        "方向键 / WASD 滑动方块\n点击或滑动移动数字块\nESC 返回游戏列表");
    mSubtitle = panel.subtitle;
    mMovesText = panel.scoreValue;
    mTimeText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root, 420, 420), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int moves, int solved) {
        updateState(moves, solved);
    });
    mRestartBtn->setOnClickListener([this](View&) {
        mView->reset();
    });

    updateState(mView->getMoves(), mView->isSolved() ? 1 : 0);
}

bool EggSliderGame::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    switch (key) {
    case egg::Key::Up:    mView->moveDirection(0, -1); return true;
    case egg::Key::Down:  mView->moveDirection(0, 1); return true;
    case egg::Key::Left:  mView->moveDirection(-1, 0); return true;
    case egg::Key::Right: mView->moveDirection(1, 0); return true;
    case egg::Key::Confirm:
        if (mView->isSolved()) {
            mView->reset();
            return true;
        }
        return false;
    default:
        return false;
    }
}

void EggSliderGame::onTick() {
    if (mView->isSolved()) return;
    ++mSeconds;
    if (mTimeText) mTimeText->setText(std::to_string(mSeconds));
}

void EggSliderGame::updateState(int moves, int solved) {
    if (moves == 0) {
        mSeconds = 0;
        if (mTimeText) mTimeText->setText("0");
    }
    if (mMovesText) mMovesText->setText(std::to_string(moves));

    if (solved) {
        if (mSubtitle) mSubtitle->setText("拼好了！点击重开");
        stopTick();
    } else {
        if (mSubtitle) mSubtitle->setText("SLIDE PUZZLE");
        if (!isTickRunning()) startTick(TICK_MS);
    }
}
