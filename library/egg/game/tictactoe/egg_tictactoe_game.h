/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/tictactoe/egg_tictactoe_game.h
 * @Description: 井字棋小游戏（人机 / 双人对战）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_TICTACTOE_GAME_H__
#define __EGG_TICTACTOE_GAME_H__

#include "egg_game.h"

class TicTacToeView;

namespace cdroid {
    class TextView;
}

class EggTicTacToeGame : public EggGame {
public:
    EggTicTacToeGame();
    ~EggTicTacToeGame() override;

    /// @brief 游戏注册信息
    static EggGameInfo info();

    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int result);
    void toggleMode();
    void updateModeUI();

private:
    TicTacToeView*    mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreLabel{ nullptr };
    cdroid::TextView* mExtraLabel{ nullptr };
    cdroid::TextView* mWinText{ nullptr };
    cdroid::TextView* mLoseText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
    cdroid::TextView* mModeBtn{ nullptr };
};

#endif // !__EGG_TICTACTOE_GAME_H__
