/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2024-05-23 00:04:17
 * @LastEditTime: 2026-11-18 10:00:31
 * @FilePath: /kk_frame/src/app/page/view/page_home.cc
 * @Description: 主页面
 * @BugList:
 *
 * Copyright (c) 2025 by Ricken, All Rights Reserved.
 *
**/

#include "page_home.h"
#include "wind_mgr.h"

#include <core/systemclock.h>

#include "library_config.h"

namespace {
    const int     EGG_TAP_COUNT = 5;        // 触发彩蛋的连点次数
    const int64_t EGG_TAP_INTERVAL = 800;   // 连点最大间隔（毫秒）
}

PAGE_REGISTER(PAGE_HOME, HomePage);

HomePage::HomePage() :PageBase("@layout/page_home") {
    initUI();
}

HomePage::~HomePage() { }

int8_t HomePage::getType() const {
    return PAGE_HOME;
}

bool HomePage::canAutoRecycle() const {
    return false;
}

void HomePage::setView() {
#if PRJ_LIB_ENABLED(EGG)
    // 彩蛋入口：快速连点主页标题 5 次进入 2048 小游戏
    click(AppRid::hello, [this](View&) {
        const int64_t now = SystemClock::uptimeMillis();
        if (mTapCount > 0 && now - mLastTapTime > EGG_TAP_INTERVAL) {
            mTapCount = 0;
        }
        mLastTapTime = now;
        if (++mTapCount < EGG_TAP_COUNT) return;
        mTapCount = 0;
        g_windMgr->showPage(PAGE_EGG);
    });
#endif
}

void HomePage::onAttach() {
    startTick();
}

void HomePage::onDetach() {
    stopTick();
    mTapCount = 0;
}

void HomePage::onTick(int64_t now) {
}
