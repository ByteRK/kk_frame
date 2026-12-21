/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/pianotiles/egg_pianotiles_game.h
 * @Description: 别踩白块小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_PIANOTILES_GAME_H__
#define __EGG_PIANOTILES_GAME_H__

#include "egg_game.h"

class PianoTilesView;

namespace cdroid {
    class TextView;
}

class EggPianoTilesGame : public EggGame {
public:
    EggPianoTilesGame();
    ~EggPianoTilesGame() override;

    static EggGameInfo info();
    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int score, int gameOver);
    void onTick() override;

private:
    PianoTilesView*   mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mScoreText{ nullptr };
    cdroid::TextView* mBestText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
};

#endif // !__EGG_PIANOTILES_GAME_H__
