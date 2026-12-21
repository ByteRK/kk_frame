/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/memory/egg_memory_game.h
 * @Description: 记忆翻牌小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_MEMORY_GAME_H__
#define __EGG_MEMORY_GAME_H__

#include "egg_game.h"

class MemoryView;

namespace cdroid {
    class TextView;
}

class EggMemoryGame : public EggGame {
public:
    EggMemoryGame();
    ~EggMemoryGame() override;

    /// @brief 游戏注册信息
    static EggGameInfo info();

    bool onKeyEvent(cdroid::KeyEvent& evt) override;

protected:
    void onTick() override;

private:
    void buildUI();
    void updateState(int moves, int matched);

private:
    MemoryView*       mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mMovesText{ nullptr };
    cdroid::TextView* mPairsText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
};

#endif // !__EGG_MEMORY_GAME_H__
