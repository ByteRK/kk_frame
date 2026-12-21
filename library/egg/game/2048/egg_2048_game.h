/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/2048/egg_2048_game.h
 * @Description: 2048 小游戏（彩蛋库内置小游戏）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_2048_GAME_H__
#define __EGG_2048_GAME_H__

#include "egg_game.h"

class Game2048View;

namespace cdroid {
    class TextView;
}

class Egg2048Game : public EggGame {
public:
    Egg2048Game();
    ~Egg2048Game() override;

    /// @brief 游戏注册信息
    static EggGameInfo info();


    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateScore(int score);

private:
    Game2048View*     mBoard{ nullptr };        // 2048 棋盘控件
    cdroid::TextView* mSubtitle{ nullptr };     // 副标题（兼作达成提示）
    cdroid::TextView* mScoreText{ nullptr };    // 当前分数
    cdroid::TextView* mBestText{ nullptr };     // 最高分数
    cdroid::TextView* mRestartBtn{ nullptr };   // 重新开始按钮
};

#endif // !__EGG_2048_GAME_H__
