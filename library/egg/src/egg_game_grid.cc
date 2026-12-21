/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/src/egg_game_grid.cc
 * @Description: 彩蛋游戏首页卡片网格选择页（分类标签 + 6x2 分页 + 键盘 / 触摸）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_game_grid.h"
#include "egg_style.h"

#include <view/gravity.h>

#include <algorithm>
#include <cmath>
#include <string>

DECLARE_WIDGET(EggGameGrid);

namespace {

    const int COLS = 4;
    const int ROWS = 2;
    const int PAGE_SIZE = COLS * ROWS;

    // 以下尺寸单位为 dp，运行时通过 egg::style::px() 缩放
    const int TAB_H = 34;
    const int TAB_W = 148;
    const int TAB_SPACING = 12;
    const int TAB_GAP = 10;
    const int CARD_GAP = 14;
    const int ARROW_W = 34;
    const int PAGE_TEXT_W = 70;
    const int CTRL_GAP = 8;

    int D(int v) { return egg::style::px(v); }

} // namespace

EggGameGrid::EggGameGrid(int w, int h) : View(w, h) {
    setBackground(nullptr);
}

EggGameGrid::EggGameGrid(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    setBackground(nullptr);
}

EggGameGrid::~EggGameGrid() { }

void EggGameGrid::setGames(const std::vector<EggGameInfo>& games) {
    mGames = games;
    buildTabs();
    mTab = 0;
    mSelected = 0;
    invalidate();
}

void EggGameGrid::buildTabs() {
    mTabs.clear();
    Tab all;
    all.name = "全部";
    for (int i = 0; i < static_cast<int>(mGames.size()); ++i) all.indices.push_back(i);
    mTabs.push_back(all);

    auto addCategory = [this](const std::string& category) {
        if (category.empty()) return;
        for (const auto& tab : mTabs)
            if (tab.name == category) return;
        Tab tab;
        tab.name = category;
        for (int i = 0; i < static_cast<int>(mGames.size()); ++i)
            if (mGames[i].category == category) tab.indices.push_back(i);
        if (!tab.indices.empty()) mTabs.push_back(tab);
    };

    static const char* kPreferred[] = { "棋牌", "益智", "街机" };
    for (const char* category : kPreferred) addCategory(category);
    for (const auto& game : mGames) addCategory(game.category);
}

int EggGameGrid::currentCount() const {
    if (mTab < 0 || mTab >= static_cast<int>(mTabs.size())) return 0;
    return static_cast<int>(mTabs[mTab].indices.size());
}

int EggGameGrid::currentPage() const {
    return mSelected / PAGE_SIZE;
}

int EggGameGrid::pageCount() const {
    const int count = currentCount();
    return count <= 0 ? 1 : (count + PAGE_SIZE - 1) / PAGE_SIZE;
}

int EggGameGrid::getSelectedIndex() const {
    if (currentCount() <= 0) return -1;
    if (mSelected < 0 || mSelected >= currentCount()) return -1;
    return mTabs[mTab].indices[mSelected];
}

int EggGameGrid::cardWidth() const {
    const int w = getWidth();
    if (w <= 0) return 0;
    return std::max(1, (w - D(CARD_GAP) * (COLS - 1)) / COLS);
}

int EggGameGrid::cardHeight() const {
    const int h = getHeight();
    if (h <= 0) return 0;
    const int gridH = h - D(TAB_H) - D(TAB_GAP) - D(CARD_GAP);
    return std::max(1, gridH / ROWS);
}

void EggGameGrid::setLocalSelection(int local) {
    const int count = currentCount();
    if (count <= 0) return;
    local = std::max(0, std::min(count - 1, local));
    if (local == mSelected) return;
    mSelected = local;
    invalidate();
}

void EggGameGrid::changePage(int delta) {
    const int count = currentCount();
    const int pages = pageCount();
    const int page = currentPage() + delta;
    if (count <= 0 || page < 0 || page >= pages) return;
    mSelected = std::min(count - 1, page * PAGE_SIZE);
    invalidate();
}

void EggGameGrid::moveSelection(int dx, int dy) {
    const int count = currentCount();
    if (count <= 0) return;

    int index = mSelected;
    if (dx != 0) {
        index = std::max(0, std::min(count - 1, index + dx));
    } else if (dy != 0) {
        const int next = index + dy * COLS;
        if (next < 0 || next >= count) return;
        index = next;
    } else {
        return;
    }
    if (index == mSelected) return;
    mSelected = index;
    invalidate();
}

void EggGameGrid::nextCategory() {
    if (mTabs.size() <= 1) return;
    mTab = (mTab + 1) % static_cast<int>(mTabs.size());
    mSelected = 0;
    invalidate();
}

void EggGameGrid::setCategory(int tabIndex) {
    if (tabIndex < 0 || tabIndex >= static_cast<int>(mTabs.size())) return;
    mTab = tabIndex;
    mSelected = 0;
    invalidate();
}

bool EggGameGrid::onTouchEvent(cdroid::MotionEvent& evt) {
    if (evt.getAction() != cdroid::MotionEvent::ACTION_UP) return true;

    const int w = getWidth();
    const int h = getHeight();
    if (w <= 0 || h <= 0) return true;
    const float x = evt.getX();
    const float y = evt.getY();

    const int th = D(TAB_H);
    if (y >= 0.f && y <= th) {
        // 分类标签
        const int tw = D(TAB_W);
        const int ts = D(TAB_SPACING);
        for (int i = 0; i < static_cast<int>(mTabs.size()); ++i) {
            const int tx = i * (tw + ts);
            if (x >= tx && x <= tx + tw) {
                setCategory(i);
                return true;
            }
        }
        // 翻页按钮
        if (pageCount() > 1) {
            const int aw = D(ARROW_W);
            const int pw = D(PAGE_TEXT_W);
            const int cg = D(CTRL_GAP);
            const int total = aw * 2 + pw + cg * 2;
            const int leftX = w - total;
            const int rightX = leftX + aw + cg + pw + cg;
            if (x >= leftX && x <= leftX + aw) {
                changePage(-1);
                return true;
            }
            if (x >= rightX && x <= rightX + aw) {
                changePage(1);
                return true;
            }
        }
        return true;
    }

    // 卡片
    const int gy = th + D(TAB_GAP);
    const int ch = cardHeight();
    const int cw = cardWidth();
    const int cg = D(CARD_GAP);
    if (ch <= 0 || cw <= 0) return true;
    const int relY = static_cast<int>(y) - gy;
    if (relY < 0) return true;
    const int row = relY / (ch + cg);
    const int inRowY = relY % (ch + cg);
    if (row < 0 || row >= ROWS || inRowY > ch) return true;
    const int col = static_cast<int>(x) / (cw + cg);
    const int inColX = static_cast<int>(x) % (cw + cg);
    if (col < 0 || col >= COLS || inColX > cw) return true;

    const int count = currentCount();
    const int local = currentPage() * PAGE_SIZE + row * COLS + col;
    if (local < 0 || local >= count) return true;

    setLocalSelection(local);
    if (mOnActivate) mOnActivate(mTabs[mTab].indices[local]);
    return true;
}

void EggGameGrid::drawCard(cdroid::Canvas& canvas, const EggGameInfo& info,
    int slot, bool selected) const {
    using namespace egg::style;

    const int cw = cardWidth();
    const int ch = cardHeight();
    const int cg = D(CARD_GAP);
    const int row = slot / COLS;
    const int col = slot % COLS;
    const int x = col * (cw + cg);
    const int y = D(TAB_H) + D(TAB_GAP) + row * (ch + cg);

    drawRoundRect(canvas, x, y, cw, ch, D(12));
    canvas.set_color(selected ? ARGB_CARD_SELECTED : ARGB_CARD);
    canvas.fill_preserve();
    canvas.set_color(selected ? ARGB_BORDER_BRIGHT : ARGB_BORDER);
    canvas.set_line_width(D(selected ? 3 : 2));
    canvas.stroke();

    // 内容裁剪在卡片内，避免文字溢出到相邻卡片
    canvas.save();
    canvas.rectangle(x, y, cw, ch);
    canvas.clip();

    const int pad = D(12);
    const int badge = D(40);
    const int badgeY = y + D(9);
    drawRoundRect(canvas, x + pad, badgeY, badge, badge, D(9));
    canvas.set_color(info.accent ? info.accent : ARGB_CYAN);
    canvas.fill();

    const int iconLen = static_cast<int>(info.icon.size());
    const int iconSize = iconLen <= 2 ? D(22) : (iconLen <= 4 ? D(17) : D(11));
    drawText(canvas, info.icon, x + pad, badgeY, badge, badge, iconSize,
        ARGB_BUTTON_TEXT, "@font/bebas", Gravity::CENTER);

    const int textX = x + pad + badge + D(10);
    const int textW = cw - pad * 2 - badge - D(10);
    drawText(canvas, info.name, textX, y + D(10), textW, D(24), D(18),
        ARGB_TEXT, "@font/bold", Gravity::START | Gravity::CENTER_VERTICAL);
    drawText(canvas, info.desc, x + pad, y + D(53), cw - pad * 2, D(22), D(13),
        ARGB_TEXT_MUTED, "@font/regular", Gravity::START | Gravity::CENTER_VERTICAL);

    canvas.set_color(ARGB_BORDER);
    canvas.set_line_width(D(1));
    canvas.begin_new_path();
    canvas.move_to(x + pad, y + D(80));
    canvas.line_to(x + cw - pad, y + D(80));
    canvas.stroke();

    drawText(canvas, info.hint, x + pad, y + D(85), cw - pad * 2, D(22), D(12),
        selected ? ARGB_CYAN : ARGB_TEXT_DIM, "@font/regular",
        Gravity::START | Gravity::CENTER_VERTICAL);

    if (selected) {
        canvas.begin_new_path();
        canvas.arc(x + cw - D(16), y + D(16), D(6), 0, 2.0 * M_PI);
        canvas.set_color(ARGB_YELLOW);
        canvas.fill();
    }
    canvas.restore();
}

void EggGameGrid::drawPageControls(cdroid::Canvas& canvas) const {
    using namespace egg::style;

    const int w = getWidth();
    const int th = D(TAB_H);
    const int aw = D(ARROW_W);
    const int pw = D(PAGE_TEXT_W);
    const int cg = D(CTRL_GAP);
    const int total = aw * 2 + pw + cg * 2;
    const int leftX = w - total;
    const int rightX = leftX + aw + cg + pw + cg;
    const int page = currentPage() + 1;
    const int pages = pageCount();

    auto drawArrow = [&](int x, const char* symbol, bool enabled) {
        drawRoundRect(canvas, x, 0, aw, th, D(8));
        canvas.set_color(ARGB_KEYCAP);
        canvas.fill_preserve();
        canvas.set_color(enabled ? ARGB_BORDER_BRIGHT : ARGB_BORDER);
        canvas.set_line_width(D(2));
        canvas.stroke();
        drawText(canvas, symbol, x, 0, aw, th, D(18),
            enabled ? ARGB_TEXT : ARGB_TEXT_DIM, "@font/bebas", Gravity::CENTER);
    };
    drawArrow(leftX, "<", currentPage() > 0);
    drawArrow(rightX, ">", currentPage() + 1 < pages);
    drawText(canvas, std::to_string(page) + " / " + std::to_string(pages),
        leftX + aw + cg, 0, pw, th, D(16), ARGB_TEXT_MUTED, "@font/bebas", Gravity::CENTER);
}

void EggGameGrid::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const int w = getWidth();
    const int h = getHeight();
    if (w <= 0 || h <= 0) return;

    const int th = D(TAB_H);
    const int tw = D(TAB_W);
    const int ts = D(TAB_SPACING);

    // 分类标签
    for (int i = 0; i < static_cast<int>(mTabs.size()); ++i) {
        const int x = i * (tw + ts);
        drawRoundRect(canvas, x, 0, tw, th, th * 0.5);
        if (i == mTab) {
            canvas.set_color(ARGB_CARD_SELECTED);
            canvas.fill_preserve();
            canvas.set_color(ARGB_BORDER_BRIGHT);
            canvas.set_line_width(D(2));
            canvas.stroke();
        } else {
            canvas.set_color(ARGB_KEYCAP);
            canvas.fill_preserve();
            canvas.set_color(ARGB_BORDER);
            canvas.set_line_width(D(1));
            canvas.stroke();
        }
        const std::string text = mTabs[i].name + " "
            + std::to_string(mTabs[i].indices.size());
        drawText(canvas, text, x, 0, tw, th, D(15),
            i == mTab ? ARGB_TEXT : ARGB_TEXT_MUTED, "@font/medium", Gravity::CENTER);
    }

    if (pageCount() > 1) drawPageControls(canvas);

    const int count = currentCount();
    const int page = currentPage();
    for (int slot = 0; slot < PAGE_SIZE; ++slot) {
        const int local = page * PAGE_SIZE + slot;
        if (local >= count) break;
        const int global = mTabs[mTab].indices[local];
        drawCard(canvas, mGames[global], slot, local == mSelected);
    }
}
