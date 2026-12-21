/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/include/egg_game_box.h
 * @Description: 彩蛋游戏机容器组件（分类卡片网格选择页 + 游戏运行页 + 按键分发）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_GAME_BOX_H__
#define __EGG_GAME_BOX_H__

#include <widget/relativelayout.h>
#include <view/keyevent.h>
#include <functional>
#include <string>
#include <vector>

#include "egg_game.h"

namespace cdroid {
    class TextView;
    class LinearLayout;
}

class EggGameGrid;

class EggGameBox : public cdroid::RelativeLayout {
public:
    DECLARE_UIEVENT(void, OnExit);
    using GameCreator = std::function<EggGame*()>;

private:
    struct GameSlot {
        EggGameInfo info;
        GameCreator creator;
    };

    cdroid::RelativeLayout* mSelectLayer{ nullptr };   // 游戏选择层
    cdroid::RelativeLayout* mGameLayer{ nullptr };     // 游戏运行层
    cdroid::TextView*       mMenuBtn{ nullptr };       // 游戏内返回菜单按钮
    cdroid::TextView*       mExitBtn{ nullptr };       // 选择页退出按钮（触摸）
    EggGameGrid*            mGrid{ nullptr };          // 分类卡片网格选择页
    EggGame*                mCurrentGame{ nullptr };   // 当前游戏
    std::vector<GameSlot>   mSlots;                    // 已注册小游戏
    int                     mCurrentIndex{ -1 };       // 当前运行游戏索引
    bool                    mInGame{ false };          // 是否处于游戏运行中
    OnExit                  mOnExit{ nullptr };        // 退出/返回回调

public:
    EggGameBox(int w, int h);
    EggGameBox(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~EggGameBox() override;

    /// @brief 注册小游戏（同名覆盖；卡片内容来自 EggGameInfo）
    static bool registerGame(const EggGameInfo& info, GameCreator creator);

    /// @brief 设置退出/返回回调（选择页 BACK/ESC 触发）
    void setOnExit(OnExit cb);

    /// @brief 页面按键转发：选择页负责网格导航/启动/切换分类，游戏页负责转发给当前游戏
    bool handleKey(cdroid::KeyEvent& evt);

    /// @brief 回到游戏选择页（并销毁当前游戏）
    void showGameList();

    /// @brief 重新开始当前游戏
    void restartCurrentGame();

    int getGameCount() const;
    int getCurrentGameIndex() const;
    bool isInGame() const;

protected:
    void dispatchDraw(cdroid::Canvas& canvas) override;

private:
    void init();
    void buildUI();
    void buildSelectLayer();
    void buildGameLayer();
    void launchGame(int index);
    void destroyCurrentGame();
    void createCurrentGame();
};

#endif // !__EGG_GAME_BOX_H__
