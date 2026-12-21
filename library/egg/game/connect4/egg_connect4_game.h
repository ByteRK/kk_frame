/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/connect4/egg_connect4_game.h
 * @Description: 四子棋小游戏（人机 / 双人对战）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_CONNECT4_GAME_H__
#define __EGG_CONNECT4_GAME_H__

#include "egg_game.h"

class Connect4View;

namespace cdroid {
    class TextView;
}

class EggConnect4Game : public EggGame {
public:
    EggConnect4Game();
    ~EggConnect4Game() override;

    static EggGameInfo info();
    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int result);
    void toggleMode();
    void updateModeUI();

private:
    Connect4View*     mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreLabel{ nullptr };
    cdroid::TextView* mExtraLabel{ nullptr };
    cdroid::TextView* mWinText{ nullptr };
    cdroid::TextView* mLoseText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
    cdroid::TextView* mModeBtn{ nullptr };
};

#endif // !__EGG_CONNECT4_GAME_H__
