/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/breakout/egg_breakout_game.h
 * @Description: 打砖块小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_BREAKOUT_GAME_H__
#define __EGG_BREAKOUT_GAME_H__

#include "egg_game.h"

class BreakoutView;

namespace cdroid {
    class TextView;
}

class EggBreakoutGame : public EggGame {
public:
    EggBreakoutGame();
    ~EggBreakoutGame() override;

    /// @brief 游戏注册信息
    static EggGameInfo info();


    bool onKeyEvent(cdroid::KeyEvent& evt) override;

protected:
    void onTick() override;

private:
    void buildUI();
    void updateState(int score, int lives);

private:
    BreakoutView*     mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreText{ nullptr };
    cdroid::TextView* mLivesText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
    bool              mLeftDown{ false };
    bool              mRightDown{ false };
};

#endif // !__EGG_BREAKOUT_GAME_H__
