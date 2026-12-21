/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/whack/egg_whack_game.h
 * @Description: 打地鼠小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_WHACK_GAME_H__
#define __EGG_WHACK_GAME_H__

#include "egg_game.h"

class WhackView;

namespace cdroid {
    class TextView;
}

class EggWhackGame : public EggGame {
public:
    EggWhackGame();
    ~EggWhackGame() override;

    /// @brief 游戏注册信息
    static EggGameInfo info();

    bool onKeyEvent(cdroid::KeyEvent& evt) override;

protected:
    void onTick() override;

private:
    void buildUI();
    void updateState(int score, int seconds);

private:
    WhackView*        mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreText{ nullptr };
    cdroid::TextView* mTimeText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
};

#endif // !__EGG_WHACK_GAME_H__
