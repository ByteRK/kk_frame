/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/snake/egg_snake_game.h
 * @Description: 贪吃蛇小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_SNAKE_GAME_H__
#define __EGG_SNAKE_GAME_H__

#include "egg_game.h"

class SnakeView;

namespace cdroid {
    class TextView;
}

class EggSnakeGame : public EggGame {
public:
    EggSnakeGame();
    ~EggSnakeGame() override;

    /// @brief 游戏注册信息
    static EggGameInfo info();


    bool onKeyEvent(cdroid::KeyEvent& evt) override;

protected:
    void onTick() override;

private:
    void buildUI();
    void updateScore(int score);

private:
    SnakeView*        mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreText{ nullptr };
    cdroid::TextView* mBestText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
    int               mTickMs{ 150 };
};

#endif // !__EGG_SNAKE_GAME_H__
