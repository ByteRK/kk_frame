/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/src/egg_style.h
 * @Description: 彩蛋库统一主题样式（颜色、尺寸、控件构建、绘制辅助集中定义）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_STYLE_H__
#define __EGG_STYLE_H__

#include <core/canvas.h>
#include <drawables/drawable.h>
#include <drawables/gradientdrawable.h>
#include <widget/linearlayout.h>
#include <widget/textview.h>

#include <cstdint>
#include <string>

namespace egg {
namespace style {

    // ==================== 复古游戏机调色板 ====================
    constexpr uint32_t ARGB_BG_TOP        = 0xFF070B14u;
    constexpr uint32_t ARGB_BG_CENTER     = 0xFF0F1830u;
    constexpr uint32_t ARGB_BG_END        = 0xFF1B1440u;
    constexpr uint32_t ARGB_SCREEN        = 0xFF0C1324u;
    constexpr uint32_t ARGB_CARD          = 0xFF101A30u;
    constexpr uint32_t ARGB_CARD_SELECTED = 0xFF18294Au;
    constexpr uint32_t ARGB_PANEL         = 0xFF111C33u;
    constexpr uint32_t ARGB_CELL          = 0xFF1A2742u;
    constexpr uint32_t ARGB_GRID          = 0xFF2B3F63u;
    constexpr uint32_t ARGB_GRID_LINE     = 0x332B3F63u;
    constexpr uint32_t ARGB_BORDER        = 0xFF2B3F63u;
    constexpr uint32_t ARGB_BORDER_BRIGHT = 0xFF39E6FFu;

    constexpr uint32_t ARGB_CYAN          = 0xFF39E6FFu;
    constexpr uint32_t ARGB_PINK          = 0xFFFF4FA3u;
    constexpr uint32_t ARGB_YELLOW        = 0xFFFFD84Du;
    constexpr uint32_t ARGB_GREEN         = 0xFF5CFF8Fu;
    constexpr uint32_t ARGB_ORANGE        = 0xFFFF9F43u;
    constexpr uint32_t ARGB_ORANGE_PRESS  = 0xFFFF7A1Au;
    constexpr uint32_t ARGB_PURPLE        = 0xFFB388FFu;
    constexpr uint32_t ARGB_BLUE          = 0xFF3F7BFFu;

    constexpr uint32_t ARGB_TEXT          = 0xFFEAF2FFu;
    constexpr uint32_t ARGB_TEXT_MUTED    = 0xFF9FB3D9u;
    constexpr uint32_t ARGB_TEXT_DIM      = 0xFF6F84ADu;
    constexpr uint32_t ARGB_BUTTON_TEXT   = 0xFF0B1020u;
    constexpr uint32_t ARGB_KEYCAP        = 0xFF1A2742u;
    constexpr uint32_t ARGB_OVERLAY       = 0xB3000000u;
    constexpr uint32_t ARGB_CARD_DIM      = 0x73070B14u;
    constexpr uint32_t ARGB_CENTER_GLOW   = 0x2239E6FFu;

    // 2048 方块配色
    constexpr uint32_t ARGB_TILE_2        = 0xFF24345Au;
    constexpr uint32_t ARGB_TILE_4        = 0xFF2E4578u;
    constexpr uint32_t ARGB_TILE_8        = 0xFF2F6FEDu;
    constexpr uint32_t ARGB_TILE_16       = 0xFF2C8CFFu;
    constexpr uint32_t ARGB_TILE_32       = 0xFF22B8FFu;
    constexpr uint32_t ARGB_TILE_64       = 0xFF39E6FFu;
    constexpr uint32_t ARGB_TILE_128      = 0xFF5CFF8Fu;
    constexpr uint32_t ARGB_TILE_256      = 0xFFA6FF4Du;
    constexpr uint32_t ARGB_TILE_512      = 0xFFFFD84Du;
    constexpr uint32_t ARGB_TILE_1024     = 0xFFFF9F43u;
    constexpr uint32_t ARGB_TILE_2048     = 0xFFFF4FA3u;
    constexpr uint32_t ARGB_TILE_SUPER    = 0xFFB388FFu;
    constexpr uint32_t ARGB_TILE_TEXT_DARK  = 0xFF0A0E1Au;
    constexpr uint32_t ARGB_TILE_TEXT_LIGHT = 0xFFEAF2FFu;

    // ==================== 布局尺寸（dp） ====================
    constexpr int BOARD_SIZE   = 420;   // 游戏棋盘尺寸
    constexpr int PANEL_WIDTH  = 380;   // 游戏侧边信息面板宽度
    constexpr int CONTENT_GAP  = 44;    // 棋盘与面板间距

    // ==================== 工具函数 ====================
    int px(int value);                  // dp/sp 转像素
    int argb(uint32_t color);           // uint32 颜色转 int

    // ==================== 背景 / 控件构建 ====================
    cdroid::GradientDrawable* pageBg();
    cdroid::GradientDrawable* screenBg();
    cdroid::GradientDrawable* solidBg(uint32_t color, int radius,
        uint32_t strokeColor = 0, int strokeWidth = 0);
    cdroid::GradientDrawable* cardBg(bool selected);
    cdroid::Drawable* buttonBg();
    cdroid::Drawable* keyCapBg();

    cdroid::LinearLayout* createBox(int orientation,
        int width = cdroid::LayoutParams::WRAP_CONTENT,
        int height = cdroid::LayoutParams::WRAP_CONTENT);
    cdroid::TextView* createText(const std::string& text, int textSize, uint32_t color,
        const char* family,
        int width = cdroid::LayoutParams::WRAP_CONTENT,
        int height = cdroid::LayoutParams::WRAP_CONTENT,
        int gravity = cdroid::Gravity::START | cdroid::Gravity::TOP);
    cdroid::TextView* createButton(const std::string& text, int width, int height);
    cdroid::LinearLayout::LayoutParams* llp(cdroid::View* view);

    // ==================== 小游戏通用面板 ====================
    struct GamePanel {
        cdroid::LinearLayout* root{ nullptr };
        cdroid::TextView* subtitle{ nullptr };
        cdroid::TextView* scoreLabel{ nullptr };
        cdroid::TextView* extraLabel{ nullptr };
        cdroid::TextView* scoreValue{ nullptr };
        cdroid::TextView* extraValue{ nullptr };
        cdroid::TextView* restartBtn{ nullptr };
    };

    /// @brief 构建统一的游戏侧边面板（标题/副标题/两个数据框/说明/重新开始按钮）
    GamePanel createGamePanel(const std::string& title, const std::string& subtitle,
        const std::string& scoreLabel, const std::string& extraLabel,
        const std::string& note);

    /// @brief 构建统一的「棋盘 + 面板」横向布局
    /// @param boardWidth / boardHeight 游戏区尺寸（dp），各游戏可按需自定义，默认 420x420
    cdroid::LinearLayout* createGameRoot(cdroid::View* board, cdroid::LinearLayout* panel,
        int boardWidth = BOARD_SIZE, int boardHeight = BOARD_SIZE);

    // ==================== 绘制辅助 ====================
    uint32_t tileColor(int value);
    uint32_t tileTextColor(int value);

    void drawRoundRect(cdroid::Canvas& canvas, double x, double y, double w, double h, double r);
    void drawBoardBackground(cdroid::Canvas& canvas, double x, double y, double w, double h);
    void drawOverlay(cdroid::Canvas& canvas, double x, double y, double w, double h,
        const std::string& title, const std::string& hint);
    void drawScanlines(cdroid::Canvas& canvas, int width, int height);
    void drawText(cdroid::Canvas& canvas, const std::string& text,
        int x, int y, int w, int h, int textSize, uint32_t color, const char* family,
        int gravity = cdroid::Gravity::START | cdroid::Gravity::TOP);

} // namespace style
} // namespace egg

#endif // !__EGG_STYLE_H__
