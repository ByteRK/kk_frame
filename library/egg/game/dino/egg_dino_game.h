/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/dino/egg_dino_game.h
 * @Description: 恐龙快跑小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_DINO_GAME_H__
#define __EGG_DINO_GAME_H__

#include "egg_game.h"

class DinoView;

namespace cdroid {
    class TextView;
}

class EggDinoGame : public EggGame {
public:
    EggDinoGame();
    ~EggDinoGame() override;

    static EggGameInfo info();
    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int score, int gameOver);
    void onTick() override;

private:
    DinoView*         mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreText{ nullptr };
    cdroid::TextView* mBestText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
};

#endif // !__EGG_DINO_GAME_H__
