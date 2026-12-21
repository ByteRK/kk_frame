/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/link/egg_link_game.h
 * @Description: 连连看小游戏
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_LINK_GAME_H__
#define __EGG_LINK_GAME_H__

#include "egg_game.h"

class LinkView;

namespace cdroid {
    class TextView;
}

class EggLinkGame : public EggGame {
public:
    EggLinkGame();
    ~EggLinkGame() override;

    static EggGameInfo info();
    bool onKeyEvent(cdroid::KeyEvent& evt) override;

private:
    void buildUI();
    void updateState(int remaining);

private:
    LinkView*         mView{ nullptr };
    cdroid::TextView* mSubtitle{ nullptr };
    cdroid::TextView* mRemainText{ nullptr };
    cdroid::TextView* mPairsText{ nullptr };
    cdroid::TextView* mRestartBtn{ nullptr };
};

#endif // !__EGG_LINK_GAME_H__
