/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/minesweeper/egg_minesweeper_game.cc
 * @Description: 扫雷小游戏（点击翻开，长按插旗）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_minesweeper_game.h"
#include "minesweeper_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    const int TICK_MS = 50;
    const int SECOND_MS = 1000;
}

EggGameInfo EggMinesweeperGame::info() {
    EggGameInfo info;
    info.order = 65;
    info.name = "扫雷";
    info.category = "益智";
    info.desc = "翻开格子避开地雷";
    info.hint = "点击翻开 · 长按插旗";
    info.icon = "MINES";
    info.accent = egg::style::ARGB_ORANGE;
    return info;
}

EggMinesweeperGame::EggMinesweeperGame() : EggGame() {
    buildUI();
}

EggMinesweeperGame::~EggMinesweeperGame() {
    stopTick();
}

void EggMinesweeperGame::buildUI() {
    using namespace egg::style;

    mView = new MinesweeperView(0, 0);
    GamePanel panel = createGamePanel("扫雷", "MINESWEEPER", "余雷", "用时",
        "点击翻开格子，长按插旗\n方向键移动 回车翻开 F 插旗\nESC 返回游戏列表");
    mSubtitle = panel.subtitle;
    mFlagsText = panel.scoreValue;
    mTimeText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root, 420, 420), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int flagsLeft, int seconds, int result) {
        updateState(flagsLeft, seconds, result);
    });
    mRestartBtn->setOnClickListener([this](View&) {
        mElapsedMs = 0;
        mView->reset();
    });

    updateState(mView->getFlagsLeft(), mView->getSeconds(), mView->getResult());
}

bool EggMinesweeperGame::onKeyEvent(cdroid::KeyEvent& evt) {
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
    case egg::Key::Flag:
        if (!mView->isGameOver()) mView->toggleFlag();
        return true;
    default:
        return false;
    }
}

void EggMinesweeperGame::onTick() {
    mView->pollLongPress();
    if (mView->getResult() != MinesweeperView::PLAYING) {
        stopTick();
        return;
    }
    if (mView->isStarted()) {
        mElapsedMs += TICK_MS;
        if (mElapsedMs >= SECOND_MS) {
            mElapsedMs -= SECOND_MS;
            mView->tickSecond();
        }
    } else {
        mElapsedMs = 0;
    }
    if (mView->isGameOver()) stopTick();
}

void EggMinesweeperGame::updateState(int flagsLeft, int seconds, int result) {
    if (mFlagsText) mFlagsText->setText(std::to_string(flagsLeft));
    if (mTimeText) mTimeText->setText(std::to_string(seconds));

    if (mSubtitle) {
        if (result == MinesweeperView::WON) mSubtitle->setText("扫雷成功！");
        else if (result == MinesweeperView::LOST) mSubtitle->setText("踩雷了！点击重开");
        else mSubtitle->setText("MINESWEEPER");
    }

    if (result == MinesweeperView::PLAYING) {
        if (seconds == 0 && flagsLeft == MinesweeperView::MINES) mElapsedMs = 0;
        if (!isTickRunning()) startTick(TICK_MS);
    } else {
        stopTick();
    }
}
