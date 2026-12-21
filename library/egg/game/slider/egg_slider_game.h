/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/slider/egg_slider_game.h
 * @Description: 数字华容道小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_SLIDER_GAME_H__
#define __EGG_SLIDER_GAME_H__

#include "egg_game.h"

class SliderView;

namespace cdroid {
    class TextView;
}

class EggSliderGame : public EggGame {
public:
    EggSliderGame();
    ~EggSliderGame() override;

    static EggGameInfo info();
    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int moves, int solved);
    void onTick() override;

private:
    SliderView*       mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mMovesText{ nullptr };
    cdroid::TextView* mTimeText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
    int mSeconds{ 0 };
};

#endif // !__EGG_SLIDER_GAME_H__
