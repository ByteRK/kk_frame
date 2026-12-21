/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/match3/egg_match3_game.h
 * @Description: 三消小游戏（60 秒限时消除）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_MATCH3_GAME_H__
#define __EGG_MATCH3_GAME_H__

#include "egg_game.h"

class Match3View;

namespace cdroid {
    class TextView;
}

class EggMatch3Game : public EggGame {
public:
    EggMatch3Game();
    ~EggMatch3Game() override;

    static EggGameInfo info();
    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int score, int timeLeft, int gameOver);
    void onTick() override;

private:
    Match3View*       mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreText{ nullptr };
    cdroid::TextView* mTimeText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
};

#endif // !__EGG_MATCH3_GAME_H__
