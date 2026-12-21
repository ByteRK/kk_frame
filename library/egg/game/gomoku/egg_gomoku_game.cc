/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/gomoku/egg_gomoku_game.cc
 * @Description: 五子棋小游戏（人机 / 双人对战）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_gomoku_game.h"
#include "gomoku_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

namespace {
    int sWins = 0;          // 人机模式：玩家胜
    int sLoses = 0;         // 人机模式：电脑胜
    int sXWins = 0;         // 双人模式：X 胜
    int sOWins = 0;         // 双人模式：O 胜
}

EggGameInfo EggGomokuGame::info() {
    EggGameInfo info;
    info.order = 55;
    info.name = "五子棋";
    info.category = "棋牌";
    info.desc = "五子连线 · 人机 / 双人";
    info.hint = "方向键落子 · M 切换模式";
    info.icon = "GOMOKU";
    info.accent = egg::style::ARGB_CYAN;
    return info;
}

EggGomokuGame::EggGomokuGame() : EggGame() {
    buildUI();
}

EggGomokuGame::~EggGomokuGame() { }

void EggGomokuGame::buildUI() {
    using namespace egg::style;

    mView = new GomokuView(0, 0);
    GamePanel panel = createGamePanel("五子棋", "GOMOKU", "胜", "负",
        "方向键 / WASD 移动光标\n回车 / 点击棋盘落子\nM 切换模式  ESC 返回游戏列表");
    mSubtitle = panel.subtitle;
    mScoreLabel = panel.scoreLabel;
    mExtraLabel = panel.extraLabel;
    mWinText = panel.scoreValue;
    mLoseText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root, 440, 440), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mModeBtn = createText("模式：对战电脑", px(18), ARGB_BUTTON_TEXT, "@font/medium",
        px(160), px(44), Gravity::CENTER);
    mModeBtn->setBackground(buttonBg());
    llp(mModeBtn)->topMargin = px(10);
    panel.root->addView(mModeBtn);

    mView->setOnStateChange([this](int result) {
        updateState(result);
    });
    mRestartBtn->setOnClickListener([this](View&) {
        mView->reset();
    });
    mModeBtn->setOnClickListener([this](View&) {
        toggleMode();
    });

    updateModeUI();
    updateState(0);
}

bool EggGomokuGame::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    switch (key) {
    case egg::Key::Up:    mView->moveCursor(0, -1); return true;
    case egg::Key::Down:  mView->moveCursor(0, 1); return true;
    case egg::Key::Left:  mView->moveCursor(-1, 0); return true;
    case egg::Key::Right: mView->moveCursor(1, 0); return true;
    case egg::Key::Confirm:
        if (mView->getResult() != 0) mView->reset();
        else mView->confirm();
        return true;
    case egg::Key::Mode:
        toggleMode();
        return true;
    default:
        return false;
    }
}

void EggGomokuGame::toggleMode() {
    mView->setMode(mView->getMode() == GomokuView::MODE_AI
        ? GomokuView::MODE_PVP : GomokuView::MODE_AI);
    updateModeUI();
    updateState(0);
}

void EggGomokuGame::updateModeUI() {
    const bool pvp = mView->getMode() == GomokuView::MODE_PVP;
    if (mModeBtn) mModeBtn->setText(pvp ? "模式：双人对战" : "模式：对战电脑");
    if (mScoreLabel) mScoreLabel->setText(pvp ? "X胜" : "胜");
    if (mExtraLabel) mExtraLabel->setText(pvp ? "O胜" : "负");
}

void EggGomokuGame::updateState(int result) {
    const bool pvp = mView->getMode() == GomokuView::MODE_PVP;
    if (result == 1) {
        if (pvp) ++sXWins;
        else ++sWins;
    } else if (result == 2) {
        if (pvp) ++sOWins;
        else ++sLoses;
    }

    if (mSubtitle) {
        if (result == 1) mSubtitle->setText(pvp ? "X 获胜！" : "你赢了！");
        else if (result == 2) mSubtitle->setText(pvp ? "O 获胜！" : "电脑赢了！");
        else if (result == 3) mSubtitle->setText("平局！");
        else if (pvp) mSubtitle->setText(mView->getCurrentPlayer() == 1 ? "X 回合" : "O 回合");
        else mSubtitle->setText("你执 X · 电脑执 O");
    }

    if (pvp) {
        if (mWinText) mWinText->setText(std::to_string(sXWins));
        if (mLoseText) mLoseText->setText(std::to_string(sOWins));
    } else {
        if (mWinText) mWinText->setText(std::to_string(sWins));
        if (mLoseText) mLoseText->setText(std::to_string(sLoses));
    }
}
