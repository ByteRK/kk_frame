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
#include <view/motionevent.h>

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
    info.hint = "点击按钮 / 滑动操作";
    info.icon = "TETRIS";
    info.accent = egg::style::ARGB_PURPLE;
    return info;
}

EggTetrisGame::EggTetrisGame() : EggGame() {
    mHoldRunnable = [this]() {
        if (mHoldAction == HOLD_NONE) return;
        applyHold(mHoldAction);
        postDelayed(mHoldRunnable, 80);
    };
    buildUI();
    startTick(BASE_INTERVAL);
}

EggTetrisGame::~EggTetrisGame() {
    stopHold();
    stopTick();
}

void EggTetrisGame::buildUI() {
    using namespace egg::style;

    mView = new TetrisView(0, 0);
    GamePanel panel = createGamePanel("俄罗斯方块", "TETRIS", "得分", "消行",
        "点击按钮或滑动棋盘操作\n← → 移动  ↑ 旋转  ↓ 下落");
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

    // 触摸控制按钮（按住可连续移动 / 下落）
    cdroid::LinearLayout* touchRow = createBox(cdroid::LinearLayout::HORIZONTAL);
    llp(touchRow)->topMargin = px(10);
    panel.root->addView(touchRow);
    auto makeCtrl = [this](const std::string& text, HoldAction action, int leftMargin) {
        cdroid::TextView* btn = createButton(text, px(80), px(48));
        llp(btn)->leftMargin = px(leftMargin);
        btn->setOnTouchListener([this, action](View& v, cdroid::MotionEvent& evt) {
            switch (evt.getActionMasked()) {
            case cdroid::MotionEvent::ACTION_DOWN:
                v.setPressed(true);
                startHold(action);
                return true;
            case cdroid::MotionEvent::ACTION_UP:
            case cdroid::MotionEvent::ACTION_CANCEL:
                v.setPressed(false);
                stopHold();
                return true;
            default:
                return true;
            }
        });
        return btn;
    };
    touchRow->addView(makeCtrl("←", HOLD_LEFT, 0));
    touchRow->addView(makeCtrl("旋转", HOLD_ROTATE, 8));
    touchRow->addView(makeCtrl("→", HOLD_RIGHT, 8));
    touchRow->addView(makeCtrl("↓", HOLD_DOWN, 8));

    updateState(mView->getScore(), mView->getLines());
}

void EggTetrisGame::applyHold(HoldAction action) {
    if (mView == nullptr || mView->isGameOver()) return;
    switch (action) {
    case HOLD_LEFT:   mView->moveLeft(); break;
    case HOLD_RIGHT:  mView->moveRight(); break;
    case HOLD_ROTATE: mView->rotate(); break;
    case HOLD_DOWN:   mView->softDrop(); break;
    default: break;
    }
}

void EggTetrisGame::startHold(HoldAction action) {
    stopHold();
    mHoldAction = action;
    applyHold(action);
    const bool repeat = (action == HOLD_LEFT || action == HOLD_RIGHT || action == HOLD_DOWN);
    if (repeat) postDelayed(mHoldRunnable, 220);
}

void EggTetrisGame::stopHold() {
    removeCallbacks(mHoldRunnable);
    mHoldAction = HOLD_NONE;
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
        if (mSubtitle) mSubtitle->setText("游戏结束，点击棋盘重开");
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
