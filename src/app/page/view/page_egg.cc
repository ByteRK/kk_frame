/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/src/app/page/view/page_egg.cc
 * @Description: 彩蛋页面（页面实现留在主工程，界面由彩蛋库容器组件提供）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "library_config.h"

#if PRJ_LIB_ENABLED(EGG)

#include "page_egg.h"
#include "wind_mgr.h"

#include "egg_game_box.h"

#include <widget/relativelayout.h>

PAGE_REGISTER(PAGE_EGG, EggPage);

EggPage::EggPage() : PageBase() {
    initUI();
}

EggPage::~EggPage() { }

int8_t EggPage::getType() const {
    return PAGE_EGG;
}

void EggPage::setView() {
    EggGameBox* box = new EggGameBox(0, 0);
    box->setLayoutParams(new RelativeLayout::LayoutParams(
        LayoutParams::MATCH_PARENT, LayoutParams::MATCH_PARENT));
    box->setOnExit([]() {
        g_windMgr->goToPageBack();
    });
    mRootView->addView(box, new RelativeLayout::LayoutParams(
        LayoutParams::MATCH_PARENT, LayoutParams::MATCH_PARENT));
    mBox = box;
}

void EggPage::onAttach() {
    g_window->hideSidebar();
    if (mBox) mBox->showGameList();   // 每次进入彩蛋页都展示游戏选择列表
}

void EggPage::onDetach() { }

bool EggPage::onKey(KeyEvent& evt) {
    return mBox != nullptr && mBox->handleKey(evt);
}

#endif // PRJ_LIB_ENABLED(EGG)
