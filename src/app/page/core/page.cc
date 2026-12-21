/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-01-04 13:52:43
 * @LastEditTime: 2026-06-13 23:33:46
 * @FilePath: /kk_frame/src/app/page/core/page.cc
 * @Description:
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "page.h"
#include "wind_mgr.h"
#include <widget/imageview.h>

/// @brief 默认构造（无布局资源，由子类自行构建视图树）
PageBase::PageBase() :PBase() { }

/// @brief 构造
/// @param resource 资源路径
PageBase::PageBase(std::string resource) :PBase(resource) { }

/// @brief 析构
PageBase::~PageBase() { }

/// @brief 初始化UI
void PageBase::initUI() {
    mInitUIFinish = false;
    getView();
    setAnim();
    setView();
    mInitUIFinish = true;
}

/// @brief 设置返回按钮
/// @param id 返回按钮id
void PageBase::setBackBtn(int id) {
    View* v = get<View>(id);
    if (v) {
        v->setOnClickListener([](View&) {g_windMgr->goToPageBack();});
        ImageView* iv = dynamic_cast<ImageView*>(v);
        if (iv && iv->getDrawable())
            iv->getDrawable()->setFilterBitmap(true);
    }
}