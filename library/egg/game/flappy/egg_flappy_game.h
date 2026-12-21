/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/flappy/egg_flappy_game.h
 * @Description: 像素小鸟小游戏（点击拍翅穿越水管）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_FLAPPY_GAME_H__
#define __EGG_FLAPPY_GAME_H__

#include "egg_game.h"

class FlappyView;

namespace cdroid {
    class TextView;
}

class EggFlappyGame : public EggGame {
public:
    EggFlappyGame();
    ~EggFlappyGame() override;

    /// @brief 游戏注册信息
    static EggGameInfo info();

    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int score, int state);
    void onTick() override;

private:
    FlappyView*       mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreText{ nullptr };
    cdroid::TextView* mBestText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
};

#endif // !__EGG_FLAPPY_GAME_H__
