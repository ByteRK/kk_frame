/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/stack/egg_stack_game.h
 * @Description: 叠方块小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_STACK_GAME_H__
#define __EGG_STACK_GAME_H__

#include "egg_game.h"

class StackView;

namespace cdroid {
    class TextView;
}

class EggStackGame : public EggGame {
public:
    EggStackGame();
    ~EggStackGame() override;

    static EggGameInfo info();
    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int score, int gameOver);
    void onTick() override;

private:
    StackView*        mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreText{ nullptr };
    cdroid::TextView* mBestText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
};

#endif // !__EGG_STACK_GAME_H__
