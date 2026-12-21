/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/racer/egg_racer_game.h
 * @Description: 赛车躲避小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_RACER_GAME_H__
#define __EGG_RACER_GAME_H__

#include "egg_game.h"

class RacerView;

namespace cdroid {
    class TextView;
}

class EggRacerGame : public EggGame {
public:
    EggRacerGame();
    ~EggRacerGame() override;

    static EggGameInfo info();
    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int score, int gameOver);
    void onTick() override;

private:
    RacerView*        mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreText{ nullptr };
    cdroid::TextView* mBestText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
};

#endif // !__EGG_RACER_GAME_H__
