/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/minesweeper/egg_minesweeper_game.h
 * @Description: 扫雷小游戏（点击翻开，长按插旗）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_MINESWEEPER_GAME_H__
#define __EGG_MINESWEEPER_GAME_H__

#include "egg_game.h"

class MinesweeperView;

namespace cdroid {
    class TextView;
}

class EggMinesweeperGame : public EggGame {
public:
    EggMinesweeperGame();
    ~EggMinesweeperGame() override;

    /// @brief 游戏注册信息
    static EggGameInfo info();

    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int flagsLeft, int seconds, int result);
    void onTick() override;

private:
    MinesweeperView*  mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mFlagsText{ nullptr };
    cdroid::TextView* mTimeText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
    int mElapsedMs{ 0 };
};

#endif // !__EGG_MINESWEEPER_GAME_H__
