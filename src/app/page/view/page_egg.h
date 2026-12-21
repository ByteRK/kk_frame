/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/src/app/page/view/page_egg.h
 * @Description: 彩蛋页面（嵌入彩蛋库的 EggGameBox 容器组件）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __PAGE_EGG_H__
#define __PAGE_EGG_H__

#include "page.h"

class EggGameBox;

class EggPage : public PageBase {
public:
    EggPage();
    ~EggPage() override;
    int8_t getType() const override;

protected:
    void setView() override;
    void onAttach() override;
    void onDetach() override;
    bool onKey(KeyEvent& evt) override;

private:
    EggGameBox* mBox{ nullptr };    // 彩蛋小游戏容器组件
};

#endif // !__PAGE_EGG_H__
