/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2024-05-23 00:04:17
 * @LastEditTime: 2026-12-21 14:46:28
 * @FilePath: /kk_frame/src/app/page/view/page_demo.cc
 * @Description: 框架演示主页面（建议保留）
 * @BugList:
 *
 * Copyright (c) 2025 by Ricken, All Rights Reserved.
 *
**/

#include "page_demo.h"
#include "wind_mgr.h"
#include "chinese_calendar.h"

#include "library_config.h"

PAGE_REGISTER(PAGE_DEMO, DemoPage);

DemoPage::DemoPage() :PageBase("@layout/page_demo") {
    initUI();
    showChineseCalendar();
}

DemoPage::~DemoPage() { }

int8_t DemoPage::getType() const {
    return PAGE_DEMO;
}

void DemoPage::setView() {
    click(AppRid::hello, [this](View& v) {
        g_window->setKeyboardCallBack([this](const std::string &text) {
            get<TextView>(AppRid::hello)->setText(text.empty() ? "Hello World" : text);
            if (text == "Factory") {
                g_windMgr->showPage(PAGE_FACTORY);
            }
#if PRJ_LIB_ENABLED(EGG)
            else if (text == "egg") {
                g_windMgr->showPage(PAGE_EGG);
            }
#endif
        }, nullptr);
        g_window->showKeyboard("Factory", "Input Text~");
    });
    click(mRootView, [this](View& v) {
        bool isActivated = v.isActivated();
        v.setActivated(!isActivated);
        g_window->showToast(isActivated ? "Deactivated" : "Activated");
    });
}

void DemoPage::onAttach() {
    startTick();
    g_window->showSidebar();
}

void DemoPage::onDetach() {
    stopTick();
    g_window->hideKeyboard();
}

void DemoPage::onTick(int64_t now) { }

void DemoPage::showChineseCalendar() {
    ChineseCalendar::Result res = ChineseCalendar::get();
    LOGW("生肖：%s", res.zodiac.c_str());
    LOGW("农历: %s", res.lunar.toString().c_str());
    LOGW("干支: %s", res.ganzhi.toString().c_str());
    LOGW("节气: %s", res.solarTerm.toString().c_str());
}
