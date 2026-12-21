/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/tetris/egg_tetris_game.h
 * @Description: 俄罗斯方块小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_TETRIS_GAME_H__
#define __EGG_TETRIS_GAME_H__

#include "egg_game.h"

class TetrisView;

namespace cdroid {
    class TextView;
}

class EggTetrisGame : public EggGame {
public:
    EggTetrisGame();
    ~EggTetrisGame() override;

    /// @brief 游戏注册信息
    static EggGameInfo info();


    bool onKeyEvent(cdroid::KeyEvent& evt) override;

protected:
    void onTick() override;

private:
    enum HoldAction {
        HOLD_NONE,
        HOLD_LEFT,
        HOLD_RIGHT,
        HOLD_ROTATE,
        HOLD_DOWN,
    };

    void buildUI();
    void updateState(int score, int lines);
    void applyHold(HoldAction action);
    void startHold(HoldAction action);
    void stopHold();

private:
    TetrisView*       mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreText{ nullptr };
    cdroid::TextView* mLinesText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
    cdroid::Runnable  mHoldRunnable;
    HoldAction        mHoldAction{ HOLD_NONE };
    int               mTickMs{ 520 };
};

#endif // !__EGG_TETRIS_GAME_H__
