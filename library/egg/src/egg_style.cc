/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/src/egg_style.cc
 * @Description: 彩蛋库统一主题样式实现
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_style.h"

#include <core/displaymetrics.h>
#include <core/rect.h>
#include <core/typeface.h>
#include <drawables/statelistdrawable.h>
#include <drawables/stateset.h>
#include <view/gravity.h>
#include <widget/textview.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

namespace egg {
namespace style {

int px(int value) {
    return static_cast<int>(value * cdroid::DisplayMetrics::DENSITY_DEVICE / 160.0f + 0.5f);
}

int argb(uint32_t color) {
    return static_cast<int>(color);
}

cdroid::GradientDrawable* solidBg(uint32_t color, int radius, uint32_t strokeColor, int strokeWidth) {
    cdroid::GradientDrawable* bg = new cdroid::GradientDrawable();
    bg->setColor(argb(color));
    bg->setCornerRadius(radius);
    if (strokeWidth > 0) {
        bg->setStroke(strokeWidth, argb(strokeColor));
    }
    return bg;
}

cdroid::GradientDrawable* pageBg() {
    // 注意：不要使用带颜色的 GradientDrawable 构造函数，当前 Cdroid 版本未初始化渐变色停靠点
    cdroid::GradientDrawable* bg = new cdroid::GradientDrawable();
    bg->setOrientation(cdroid::GradientDrawable::BL_TR);
    bg->setColors(std::vector<int>{ argb(ARGB_BG_TOP), argb(ARGB_BG_CENTER), argb(ARGB_BG_END) });
    return bg;
}

cdroid::GradientDrawable* screenBg() {
    return solidBg(ARGB_SCREEN, px(14), ARGB_BORDER, px(2));
}

cdroid::GradientDrawable* cardBg(bool selected) {
    return solidBg(selected ? ARGB_CARD_SELECTED : ARGB_CARD, px(10),
        selected ? ARGB_BORDER_BRIGHT : ARGB_BORDER, px(selected ? 3 : 2));
}

cdroid::Drawable* buttonBg() {
    cdroid::StateListDrawable* states = new cdroid::StateListDrawable();
    states->addState(cdroid::StateSet::PRESSED_STATE_SET, solidBg(ARGB_ORANGE_PRESS, px(10)));
    states->addState(cdroid::StateSet::WILD_CARD, solidBg(ARGB_ORANGE, px(10)));
    return states;
}

cdroid::Drawable* keyCapBg() {
    return solidBg(ARGB_KEYCAP, px(5), ARGB_BORDER, px(1));
}

cdroid::LinearLayout* createBox(int orientation, int width, int height) {
    cdroid::LinearLayout* box = new cdroid::LinearLayout(0, 0);
    box->setBackground(nullptr);
    box->setOrientation(orientation);
    box->setLayoutParams(new cdroid::LinearLayout::LayoutParams(width, height));
    return box;
}

cdroid::LinearLayout::LayoutParams* llp(cdroid::View* view) {
    return static_cast<cdroid::LinearLayout::LayoutParams*>(view->getLayoutParams());
}

cdroid::TextView* createText(const std::string& text, int textSize, uint32_t color,
    const char* family, int width, int height, int gravity) {
    cdroid::TextView* tv = new cdroid::TextView(text, width, height);
    tv->setBackground(nullptr);
    tv->setTextSize(textSize);
    tv->setTextColor(argb(color));
    tv->setTypeface(cdroid::Typeface::create(family, cdroid::Typeface::NORMAL));
    tv->setGravity(gravity);
    tv->setLayoutParams(new cdroid::LinearLayout::LayoutParams(width, height));
    return tv;
}

cdroid::TextView* createButton(const std::string& text, int width, int height) {
    cdroid::TextView* btn = createText(text, px(24), ARGB_BUTTON_TEXT, "@font/medium",
        width, height, cdroid::Gravity::CENTER);
    btn->setBackground(buttonBg());
    return btn;
}

GamePanel createGamePanel(const std::string& title, const std::string& subtitle,
    const std::string& scoreLabel, const std::string& extraLabel, const std::string& note) {
    GamePanel out;

    cdroid::LinearLayout* panel = createBox(cdroid::LinearLayout::VERTICAL,
        px(PANEL_WIDTH), cdroid::LayoutParams::WRAP_CONTENT);
    out.root = panel;

    panel->addView(createText(title, px(60), ARGB_TEXT, "@font/bold"));
    out.subtitle = createText(subtitle, px(20), ARGB_CYAN, "@font/regular");
    llp(out.subtitle)->topMargin = px(2);
    panel->addView(out.subtitle);

    cdroid::LinearLayout* scoreRow = createBox(cdroid::LinearLayout::HORIZONTAL);
    llp(scoreRow)->topMargin = px(20);
    panel->addView(scoreRow);

    auto makeBox = [](const std::string& label, cdroid::TextView** valueOut,
        cdroid::TextView** labelOut) -> cdroid::LinearLayout* {
        cdroid::LinearLayout* box = createBox(cdroid::LinearLayout::VERTICAL);
        box->setBackground(solidBg(ARGB_PANEL, px(10), ARGB_BORDER, px(2)));
        box->setPadding(px(20), px(8), px(20), px(8));
        cdroid::TextView* labelView = createText(label, px(16), ARGB_TEXT_MUTED, "@font/regular");
        box->addView(labelView);
        if (labelOut) *labelOut = labelView;
        cdroid::TextView* value = createText("0", px(30), ARGB_TEXT, "@font/bold");
        llp(value)->topMargin = px(2);
        box->addView(value);
        *valueOut = value;
        return box;
    };

    scoreRow->addView(makeBox(scoreLabel, &out.scoreValue, &out.scoreLabel));
    if (!extraLabel.empty()) {
        cdroid::LinearLayout* extraBox = makeBox(extraLabel, &out.extraValue, &out.extraLabel);
        llp(extraBox)->leftMargin = px(14);
        scoreRow->addView(extraBox);
    }

    cdroid::TextView* noteView = createText(note, px(18), ARGB_TEXT_MUTED, "@font/regular");
    llp(noteView)->topMargin = px(18);
    panel->addView(noteView);

    cdroid::LinearLayout* buttons = createBox(cdroid::LinearLayout::HORIZONTAL);
    llp(buttons)->topMargin = px(20);
    panel->addView(buttons);

    out.restartBtn = createButton("重新开始", px(160), px(52));
    buttons->addView(out.restartBtn);

    return out;
}

cdroid::LinearLayout* createGameRoot(cdroid::View* board, cdroid::LinearLayout* panel,
    int boardWidth, int boardHeight) {
    cdroid::LinearLayout* content = createBox(cdroid::LinearLayout::HORIZONTAL);
    content->setGravity(cdroid::Gravity::CENTER_VERTICAL);

    board->setBackground(nullptr);
    board->setLayoutParams(new cdroid::LinearLayout::LayoutParams(
        px(boardWidth), px(boardHeight)));
    content->addView(board);

    llp(panel)->setMargins(px(CONTENT_GAP), 0, 0, 0);
    content->addView(panel);
    return content;
}

uint32_t tileColor(int value) {
    switch (value) {
    case 2:    return ARGB_TILE_2;
    case 4:    return ARGB_TILE_4;
    case 8:    return ARGB_TILE_8;
    case 16:   return ARGB_TILE_16;
    case 32:   return ARGB_TILE_32;
    case 64:   return ARGB_TILE_64;
    case 128:  return ARGB_TILE_128;
    case 256:  return ARGB_TILE_256;
    case 512:  return ARGB_TILE_512;
    case 1024: return ARGB_TILE_1024;
    case 2048: return ARGB_TILE_2048;
    default:   return value > 2048 ? ARGB_TILE_SUPER : ARGB_CELL;
    }
}

uint32_t tileTextColor(int value) {
    switch (value) {
    case 2:
    case 4:
    case 8:
    case 16:
    case 2048:
        return ARGB_TILE_TEXT_LIGHT;
    default:
        return value > 2048 ? ARGB_TILE_TEXT_DARK : ARGB_TILE_TEXT_DARK;
    }
}

void drawRoundRect(cdroid::Canvas& canvas, double x, double y, double w, double h, double r) {
    r = std::min(r, std::min(w, h) / 2.0);
    canvas.begin_new_path();
    canvas.arc(x + w - r, y + r, r, -M_PI / 2.0, 0);
    canvas.arc(x + w - r, y + h - r, r, 0, M_PI / 2.0);
    canvas.arc(x + r, y + h - r, r, M_PI / 2.0, M_PI);
    canvas.arc(x + r, y + r, r, M_PI, 3.0 * M_PI / 2.0);
    canvas.close_path();
}

void drawBoardBackground(cdroid::Canvas& canvas, double x, double y, double w, double h) {
    drawRoundRect(canvas, x, y, w, h, w * 0.03);
    canvas.set_color(ARGB_SCREEN);
    canvas.fill_preserve();
    canvas.set_color(ARGB_BORDER);
    canvas.set_line_width(px(2));
    canvas.stroke();
}

void drawOverlay(cdroid::Canvas& canvas, double x, double y, double w, double h,
    const std::string& title, const std::string& hint) {
    drawRoundRect(canvas, x, y, w, h, w * 0.03);
    canvas.set_color(ARGB_OVERLAY);
    canvas.fill();

    static cdroid::Typeface* typeface = nullptr;
    if (typeface == nullptr) {
        typeface = cdroid::Typeface::create("@font/bold", cdroid::Typeface::NORMAL);
    }

    canvas.save();
    if (typeface != nullptr) canvas.set_font_face(typeface->getFontFace()->get_font_face());
    canvas.set_color(ARGB_YELLOW);
    canvas.begin_new_path();
    canvas.set_font_size(std::min(w, h) * 0.085);
    canvas.draw_text(cdroid::Rect::Make(static_cast<int>(x), static_cast<int>(y + h * 0.32),
        static_cast<int>(w), static_cast<int>(h * 0.22)), title, cdroid::Gravity::CENTER);
    if (!hint.empty()) {
        canvas.set_color(ARGB_TEXT_MUTED);
        canvas.begin_new_path();
        canvas.set_font_size(std::min(w, h) * 0.045);
        canvas.draw_text(cdroid::Rect::Make(static_cast<int>(x), static_cast<int>(y + h * 0.56),
            static_cast<int>(w), static_cast<int>(h * 0.16)), hint, cdroid::Gravity::CENTER);
    }
    canvas.restore();
}

void drawScanlines(cdroid::Canvas& canvas, int width, int height) {
    canvas.save();
    canvas.set_color(0x20000000u);
    canvas.set_line_width(1);
    for (int y = 0; y < height; y += 3) {
        canvas.begin_new_path();
        canvas.move_to(0, y + 0.5);
        canvas.line_to(width, y + 0.5);
        canvas.stroke();
    }
    canvas.restore();
}

void drawText(cdroid::Canvas& canvas, const std::string& text,
    int x, int y, int w, int h, int textSize, uint32_t color, const char* family,
    int gravity) {
    static std::map<std::string, cdroid::Typeface*> cache;
    const std::string key = family ? family : "";
    auto it = cache.find(key);
    cdroid::Typeface* typeface = nullptr;
    if (it == cache.end()) {
        typeface = cdroid::Typeface::create(key, cdroid::Typeface::NORMAL);
        cache[key] = typeface;
    } else {
        typeface = it->second;
    }

    canvas.save();
    if (typeface != nullptr) canvas.set_font_face(typeface->getFontFace()->get_font_face());
    canvas.begin_new_path();
    canvas.set_font_size(textSize);
    canvas.set_color(color);
    canvas.draw_text(cdroid::Rect::Make(x, y, w, h), text, gravity);
    canvas.restore();
}

} // namespace style
} // namespace egg
