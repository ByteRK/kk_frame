/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2024-05-23 00:04:23
 * @LastEditTime: 2026-04-23 16:18:35
 * @FilePath: /kk_frame/src/app/page/view/page_home.h
 * @Description: 主页面
 * @BugList:
 *
 * Copyright (c) 2025 by Ricken, All Rights Reserved.
 *
**/

#ifndef __PAGE_HOME_H__
#define __PAGE_HOME_H__

#include "page.h"

class HomePage :public PageBase {
public:
    HomePage();
    ~HomePage();
    int8_t getType() const override;
    bool   canAutoRecycle() const override;

protected:
    void setView() override;
    void onAttach() override;
    void onDetach() override;
    void onTick(int64_t now) override;

private:
    int     mTapCount{ 0 };        // 标题连点计数（彩蛋入口）
    int64_t mLastTapTime{ 0 };     // 上次点击时间（毫秒）
};

#endif // !__PAGE_HOME_H__
