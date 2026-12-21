/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/pacman/egg_pacman_game.h
 * @Description: 吃豆人小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_PACMAN_GAME_H__
#define __EGG_PACMAN_GAME_H__

#include "egg_game.h"

class PacmanView;

namespace cdroid {
    class TextView;
}

class EggPacmanGame : public EggGame {
public:
    EggPacmanGame();
    ~EggPacmanGame() override;

    static EggGameInfo info();
    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int score, int lives, int result);
    void onTick() override;

private:
    PacmanView*       mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreText{ nullptr };
    cdroid::TextView* mLivesText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
};

#endif // !__EGG_PACMAN_GAME_H__
