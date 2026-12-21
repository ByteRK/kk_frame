/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/spaceshooter/egg_spaceshooter_game.h
 * @Description: 打飞机小游戏（太空侵略者风格）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_SPACESHOOTER_GAME_H__
#define __EGG_SPACESHOOTER_GAME_H__

#include "egg_game.h"

class SpaceShooterView;

namespace cdroid {
    class TextView;
}

class EggSpaceShooterGame : public EggGame {
public:
    EggSpaceShooterGame();
    ~EggSpaceShooterGame() override;

    static EggGameInfo info();
    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int score, int lives, int gameOver);
    void onTick() override;

private:
    SpaceShooterView* mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreText{ nullptr };
    cdroid::TextView* mLivesText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
    bool mLeftDown{ false };
    bool mRightDown{ false };
};

#endif // !__EGG_SPACESHOOTER_GAME_H__
