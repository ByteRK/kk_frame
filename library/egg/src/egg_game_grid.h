/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/src/egg_game_grid.h
 * @Description: 彩蛋游戏首页卡片网格选择页（分类标签 + 4x2 分页 + 键盘 / 触摸）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_GAME_GRID_H__
#define __EGG_GAME_GRID_H__

#include <view/view.h>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "egg_game.h"

class EggGameGrid : public cdroid::View {
public:
    DECLARE_UIEVENT(void, OnActivate, int index);

public:
    EggGameGrid(int w, int h);
    EggGameGrid(cdroid::Context* ctx, const cdroid::AttributeSet& attrs);
    ~EggGameGrid() override;

    /// @brief 由注册表提供卡片数据（按 EggGameInfo::category 自动生成分类标签）
    void setGames(const std::vector<EggGameInfo>& games);

    /// @brief 当前选中游戏在全部游戏中的索引
    int  getSelectedIndex() const;

    /// @brief 键盘方向键 / WASD 导航（自动跨页）
    void moveSelection(int dx, int dy);

    /// @brief 循环切换下一个分类
    void nextCategory();

    /// @brief 切换到指定分类标签（0 为“全部”）
    void setCategory(int tabIndex);

    void setOnActivate(OnActivate cb) { mOnActivate = std::move(cb); }

    bool onTouchEvent(cdroid::MotionEvent& evt) override;
    void onDraw(cdroid::Canvas& canvas) override;

private:
    struct Tab {
        std::string name;
        std::vector<int> indices;
    };

    void buildTabs();
    int  currentCount() const;
    int  currentPage() const;
    int  pageCount() const;
    int  cardWidth() const;
    int  cardHeight() const;
    void changePage(int delta);
    void setLocalSelection(int local);
    void drawCard(cdroid::Canvas& canvas, const EggGameInfo& info, int slot, bool selected) const;
    void drawPageControls(cdroid::Canvas& canvas) const;

private:
    std::vector<EggGameInfo> mGames;
    std::vector<Tab> mTabs;
    int mTab{ 0 };
    int mSelected{ 0 };
    OnActivate mOnActivate{ nullptr };
};

#endif // !__EGG_GAME_GRID_H__
