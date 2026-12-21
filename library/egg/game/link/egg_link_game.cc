/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/link/egg_link_game.cc
 * @Description: 连连看小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_link_game.h"
#include "link_view.h"
#include "egg_key.h"
#include "egg_style.h"

#include <widget/textview.h>
#include <widget/linearlayout.h>

EggGameInfo EggLinkGame::info() {
    EggGameInfo info;
    info.order = 88;
    info.name = "连连看";
    info.category = "益智";
    info.desc = "相同图案连线消除";
    info.hint = "点击两个相同图案";
    info.icon = "LINK";
    info.accent = egg::style::ARGB_BLUE;
    return info;
}

EggLinkGame::EggLinkGame() : EggGame() {
    buildUI();
}

EggLinkGame::~EggLinkGame() { }

void EggLinkGame::buildUI() {
    using namespace egg::style;

    mView = new LinkView(0, 0);
    GamePanel panel = createGamePanel("连连看", "LINK", "剩余", "配对",
        "方向键移动 回车选择\n点击两个相同图案消除\nESC 返回游戏列表");
    mSubtitle = panel.subtitle;
    mRemainText = panel.scoreValue;
    mPairsText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    addView(createGameRoot(mView, panel.root, 420, 420), new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    mView->setOnStateChange([this](int remaining) { updateState(remaining); });
    mRestartBtn->setOnClickListener([this](View&) { mView->reset(); });

    updateState(mView->getRemaining());
}

bool EggLinkGame::onKeyEvent(cdroid::KeyEvent& evt) {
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
    default:
        return false;
    }
}

void EggLinkGame::updateState(int remaining) {
    if (mRemainText) mRemainText->setText(std::to_string(remaining));
    if (mPairsText) mPairsText->setText(std::to_string((LinkView::TOTAL - remaining) / 2));
    if (mSubtitle) {
        if (mView->getResult() != 0) mSubtitle->setText("全部消除，胜利！");
        else mSubtitle->setText("LINK");
    }
}
