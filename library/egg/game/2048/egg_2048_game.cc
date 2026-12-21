/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/2048/egg_2048_game.cc
 * @Description: 2048 小游戏（彩蛋库内置小游戏，界面由代码构建）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_2048_game.h"
#include "game_2048_view.h"
#include "egg_key.h"
#include "egg_style.h"

namespace {
    int sBestScore = 0;     // 最高分（应用运行期间保留）
}

EggGameInfo Egg2048Game::info() {
    EggGameInfo info;
    info.order = 10;
    info.name = "2048";
    info.category = "益智";
    info.desc = "合并数字方块";
    info.hint = "滑动 / 方向键移动";
    info.icon = "2048";
    info.accent = egg::style::ARGB_YELLOW;
    return info;
}

Egg2048Game::Egg2048Game() : EggGame() {
    buildUI();
}

Egg2048Game::~Egg2048Game() { }

/// @brief 用代码构建 2048 游戏界面
void Egg2048Game::buildUI() {
    using namespace egg::style;

    mBoard = new Game2048View(0, 0);
    GamePanel panel = createGamePanel("2048", "滑动合并数字", "得分", "最高",
        "滑动棋盘 / 方向键移动方块\n合并相同数字，挑战 2048");
    mSubtitle = panel.subtitle;
    mScoreText = panel.scoreValue;
    mBestText = panel.extraValue;
    mRestartBtn = panel.restartBtn;

    LinearLayout* content = createGameRoot(mBoard, panel.root);
    addView(content, new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT));

    // 逻辑回调
    mBoard->setOnScoreChange([this](int score) {
        updateScore(score);
    });
    mBoard->setOnWin([this](int score) {
        updateScore(score);
        if (mSubtitle && score > 0) mSubtitle->setText("达成 2048！继续挑战");
    });
    mBoard->setOnGameOver([this](int score) {
        updateScore(score);
    });

    mRestartBtn->setOnClickListener([this](View&) {
        if (mSubtitle) mSubtitle->setText("滑动合并数字");
        mBoard->reset();
    });

    updateScore(mBoard->getScore());
}

bool Egg2048Game::onKeyEvent(cdroid::KeyEvent& evt) {
    const egg::Key key = egg::keyFromEvent(evt);
    switch (key) {
    case egg::Key::Up:    mBoard->move(Game2048View::DIR_UP); return true;
    case egg::Key::Down:  mBoard->move(Game2048View::DIR_DOWN); return true;
    case egg::Key::Left:  mBoard->move(Game2048View::DIR_LEFT); return true;
    case egg::Key::Right: mBoard->move(Game2048View::DIR_RIGHT); return true;
    case egg::Key::Confirm:
        if (mBoard->isGameOver()) {
            if (mSubtitle) mSubtitle->setText("滑动合并数字");
            mBoard->reset();
            return true;
        }
        return false;
    default:
        return false;
    }
}

void Egg2048Game::updateScore(int score) {
    if (score > sBestScore) sBestScore = score;
    if (mScoreText) mScoreText->setText(std::to_string(score));
    if (mBestText) mBestText->setText(std::to_string(sBestScore));
    if (score == 0 && mSubtitle) mSubtitle->setText("滑动合并数字");
}
