/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/reversi/egg_reversi_game.h
 * @Description: 翻转棋小游戏（人机 / 双人对战）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_REVERSI_GAME_H__
#define __EGG_REVERSI_GAME_H__

#include "egg_game.h"

class ReversiView;

namespace cdroid {
    class TextView;
}

class EggReversiGame : public EggGame {
public:
    EggReversiGame();
    ~EggReversiGame() override;

    static EggGameInfo info();
    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int result);
    void toggleMode();
    void updateModeUI();

private:
    ReversiView*      mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreLabel{ nullptr };
    cdroid::TextView* mExtraLabel{ nullptr };
    cdroid::TextView* mScore1Text{ nullptr };
    cdroid::TextView* mScore2Text{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
    cdroid::TextView* mModeBtn{ nullptr };
};

#endif // !__EGG_REVERSI_GAME_H__
