/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/frogger/egg_frogger_game.h
 * @Description: 青蛙过河小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_FROGGER_GAME_H__
#define __EGG_FROGGER_GAME_H__

#include "egg_game.h"

class FroggerView;

namespace cdroid {
    class TextView;
}

class EggFroggerGame : public EggGame {
public:
    EggFroggerGame();
    ~EggFroggerGame() override;

    static EggGameInfo info();
    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int score, int lives, int homes, int result);
    void onTick() override;

private:
    FroggerView*      mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreText{ nullptr };
    cdroid::TextView* mLivesText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
};

#endif // !__EGG_FROGGER_GAME_H__
