/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/include/egg_game.h
 * @Description: 彩蛋小游戏基类（同时作为游戏的根视图，内置通用定时器）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_GAME_H__
#define __EGG_GAME_H__

#include <widget/relativelayout.h>
#include <view/keyevent.h>

#include <cstdint>
#include <string>

/// @brief 小游戏注册信息（卡片内容由各游戏自行提供）
struct EggGameInfo {
    int         order{ 0 };                 // 排序（越小越靠前）
    std::string name;                       // 游戏名称
    std::string category;                   // 首页分类（如 棋牌 / 益智 / 街机）
    std::string desc;                       // 一句话简介
    std::string hint;                       // 操作提示
    std::string icon;                       // 卡片图标文字
    uint32_t    accent{ 0xFF39E6FFu };      // 卡片强调色
};

class EggGame : public cdroid::RelativeLayout {
public:
    EggGame();
    EggGame(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~EggGame() override;

    /// @brief 页面按键转发（方向键 / WASD 等游戏操作）
    virtual bool onKeyEvent(cdroid::KeyEvent& evt);

    /// @brief 挂载/卸载到窗口
    void onAttachedToWindow() override;
    void onDetachedFromWindow() override;

protected:
    /// @brief 启动/重启周期定时器（毫秒）
    void startTick(int intervalMs);

    /// @brief 停止周期定时器
    void stopTick();

    /// @brief 是否正在运行周期定时器
    bool isTickRunning() const { return mTickRunning; }

    /// @brief 定时器回调，由子类实现
    virtual void onTick() { }

private:
    void scheduleTick();
    void handleTick();

private:
    cdroid::Runnable mTickRunnable;         // 定时器任务
    int  mTickInterval{ 0 };                // 定时周期（毫秒）
    int  mTickGen{ 0 };                     // 重排代数，避免回调内重启导致重复排期
    bool mTickRunning{ false };             // 是否处于运行状态
};

#endif // !__EGG_GAME_H__
