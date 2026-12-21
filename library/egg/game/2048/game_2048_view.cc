/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/2048/game_2048_view.cc
 * @Description: 2048 彩蛋小游戏棋盘控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "game_2048_view.h"
#include "egg_style.h"

#include <core/canvas.h>
#include <core/rect.h>
#include <core/typeface.h>
#include <view/gravity.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>
#include <string>
#include <vector>

DECLARE_WIDGET(Game2048View);

namespace {

    /// @brief 获取随机数引擎
    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

    /// @brief 获取游戏字体（与界面字体保持一致）
    cdroid::Typeface* gameTypeface() {
        static cdroid::Typeface* typeface = nullptr;
        if (typeface == nullptr) {
            typeface = cdroid::Typeface::create("@font/bold", cdroid::Typeface::NORMAL);
        }
        return typeface;
    }

} // namespace

Game2048View::Game2048View(int w, int h) : View(w, h) {
    reset();
}

Game2048View::Game2048View(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

Game2048View::~Game2048View() { }

/// @brief 重新开始一局
void Game2048View::reset() {
    for (int r = 0; r < SIZE; ++r)
        for (int c = 0; c < SIZE; ++c)
            mCells[r][c] = 0;

    mScore = 0;
    mGameOver = false;
    mWinNotified = false;
    mTracking = false;

    spawnTile();
    spawnTile();

    if (mOnScoreChange) mOnScoreChange(mScore);
    invalidate();
}

/// @brief 当前分数
int Game2048View::getScore() const {
    return mScore;
}

/// @brief 游戏是否已结束
bool Game2048View::isGameOver() const {
    return mGameOver;
}

void Game2048View::setOnScoreChange(OnScoreChange cb) {
    mOnScoreChange = std::move(cb);
}

void Game2048View::setOnGameOver(OnGameOver cb) {
    mOnGameOver = std::move(cb);
}

void Game2048View::setOnWin(OnWin cb) {
    mOnWin = std::move(cb);
}

/// @brief 在空位随机生成一个新方块（2 或 4）
bool Game2048View::spawnTile() {
    std::vector<std::pair<int, int>> empty;
    for (int r = 0; r < SIZE; ++r)
        for (int c = 0; c < SIZE; ++c)
            if (mCells[r][c] == 0)
                empty.push_back(std::make_pair(r, c));

    if (empty.empty()) return false;

    std::uniform_int_distribution<size_t> index(0, empty.size() - 1);
    const std::pair<int, int>& pos = empty[index(randomEngine())];

    std::uniform_int_distribution<int> chance(0, 9);
    mCells[pos.first][pos.second] = (chance(randomEngine()) == 0) ? 4 : 2;
    return true;
}

/// @brief 是否仍存在空格或可合并的相邻方块
bool Game2048View::hasMoves() const {
    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            if (mCells[r][c] == 0) return true;
            if (r + 1 < SIZE && mCells[r + 1][c] == mCells[r][c]) return true;
            if (c + 1 < SIZE && mCells[r][c + 1] == mCells[r][c]) return true;
        }
    }
    return false;
}

/// @brief 单行/单列向头部滑动并合并，每个方块单次移动只合并一次
/// @param line 按移动方向排列的原始数据
/// @param gained 本次合并获得的分数
/// @return 数据是否发生变化
bool Game2048View::slideLine(int line[SIZE], int& gained) const {
    int out[SIZE] = { 0 };
    bool merged[SIZE] = { false };
    int pos = 0;
    gained = 0;

    for (int i = 0; i < SIZE; ++i) {
        const int value = line[i];
        if (value == 0) continue;

        if (pos > 0 && out[pos - 1] == value && !merged[pos - 1]) {
            out[pos - 1] = value + value;
            merged[pos - 1] = true;
            gained += value + value;
        } else {
            out[pos++] = value;
        }
    }

    bool changed = false;
    for (int i = 0; i < SIZE; ++i) {
        if (out[i] != line[i]) changed = true;
        line[i] = out[i];
    }
    return changed;
}

/// @brief 按方向执行一次滑动
bool Game2048View::doMove(int direction, int& gained) {
    bool moved = false;
    gained = 0;

    for (int i = 0; i < SIZE; ++i) {
        int line[SIZE] = { 0 };
        for (int j = 0; j < SIZE; ++j) {
            int r = 0, c = 0;
            switch (direction) {
            case DIR_UP:    r = j;            c = i;            break;
            case DIR_DOWN:  r = SIZE - 1 - j; c = i;            break;
            case DIR_LEFT:  r = i;            c = j;            break;
            case DIR_RIGHT: r = i;            c = SIZE - 1 - j; break;
            default: break;
            }
            line[j] = mCells[r][c];
        }

        int lineGain = 0;
        if (slideLine(line, lineGain)) moved = true;
        gained += lineGain;

        for (int j = 0; j < SIZE; ++j) {
            int r = 0, c = 0;
            switch (direction) {
            case DIR_UP:    r = j;            c = i;            break;
            case DIR_DOWN:  r = SIZE - 1 - j; c = i;            break;
            case DIR_LEFT:  r = i;            c = j;            break;
            case DIR_RIGHT: r = i;            c = SIZE - 1 - j; break;
            default: break;
            }
            mCells[r][c] = line[j];
        }
    }
    return moved;
}

/// @brief 按方向移动方块
bool Game2048View::move(int direction) {
    if (mGameOver) return false;
    if (direction < DIR_UP || direction > DIR_RIGHT) return false;

    int gained = 0;
    if (!doMove(direction, gained)) return false;

    if (gained > 0) {
        mScore += gained;
        if (mOnScoreChange) mOnScoreChange(mScore);
    }

    spawnTile();

    if (!mWinNotified) {
        bool win = false;
        for (int r = 0; r < SIZE && !win; ++r)
            for (int c = 0; c < SIZE; ++c)
                if (mCells[r][c] >= 2048) {
                    win = true;
                    break;
                }
        if (win) {
            mWinNotified = true;
            if (mOnWin) mOnWin(mScore);
        }
    }

    if (!hasMoves()) {
        mGameOver = true;
        if (mOnGameOver) mOnGameOver(mScore);
    }

    invalidate();
    return true;
}

/// @brief 触摸滑动操作
bool Game2048View::onTouchEvent(cdroid::MotionEvent& evt) {
    switch (evt.getAction()) {
    case cdroid::MotionEvent::ACTION_DOWN:
        mDownX = evt.getX();
        mDownY = evt.getY();
        mTracking = true;
        return true;
    case cdroid::MotionEvent::ACTION_MOVE: {
        if (!mTracking) return true;
        const float dx = evt.getX() - mDownX;
        const float dy = evt.getY() - mDownY;
        const float threshold = std::max(24.f, std::min(getWidth(), getHeight()) / 12.f);
        if (std::fabs(dx) < threshold && std::fabs(dy) < threshold) return true;

        mTracking = false;
        if (mGameOver) return true;
        if (std::fabs(dx) > std::fabs(dy)) move(dx > 0 ? DIR_RIGHT : DIR_LEFT);
        else move(dy > 0 ? DIR_DOWN : DIR_UP);
        return true;
    }
    case cdroid::MotionEvent::ACTION_UP:
        if (mTracking) {
            mTracking = false;
            if (mGameOver) reset();
        }
        return true;
    case cdroid::MotionEvent::ACTION_CANCEL:
        mTracking = false;
        return true;
    default:
        return true;
    }
}

/// @brief 绘制棋盘与方块
void Game2048View::onDraw(cdroid::Canvas& canvas) {
    const double width = getWidth();
    const double height = getHeight();
    const double side = std::min(width, height);
    if (side <= 0) return;

    const double left = (width - side) / 2.0;
    const double top = (height - side) / 2.0;
    const double gap = side * 0.022;
    const double cell = (side - gap * (SIZE + 1)) / SIZE;
    egg::style::drawBoardBackground(canvas, left, top, side, side);

    for (int r = 0; r < SIZE; ++r) {
        for (int c = 0; c < SIZE; ++c) {
            const double x = left + gap + c * (cell + gap);
            const double y = top + gap + r * (cell + gap);

            egg::style::drawRoundRect(canvas, x, y, cell, cell, cell * 0.08);
            canvas.set_color(egg::style::ARGB_CELL);
            canvas.fill();

            if (mCells[r][c] > 0) {
                drawTile(canvas, mCells[r][c], x, y, cell);
            }
        }
    }

    if (mGameOver) {
        egg::style::drawOverlay(canvas, left, top, side, side, "GAME OVER", "点击棋盘重新开始");
    }
}

/// @brief 绘制单个数字方块
void Game2048View::drawTile(cdroid::Canvas& canvas, int value, double x, double y, double size) const {
    egg::style::drawRoundRect(canvas, x, y, size, size, size * 0.08);
    canvas.set_color(egg::style::tileColor(value));
    canvas.fill();

    const std::string text = std::to_string(value);
    double textSize = size * 0.46;
    if (text.size() == 3) textSize = size * 0.38;
    else if (text.size() == 4) textSize = size * 0.30;
    else if (text.size() >= 5) textSize = size * 0.23;

    canvas.save();
    cdroid::Typeface* typeface = gameTypeface();
    if (typeface != nullptr) canvas.set_font_face(typeface->getFontFace()->get_font_face());
    canvas.begin_new_path();
    canvas.set_font_size(textSize);
    canvas.set_color(egg::style::tileTextColor(value));
    canvas.draw_text(cdroid::Rect::Make(
        static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y)),
        static_cast<int>(std::ceil(size)), static_cast<int>(std::ceil(size))),
        text, cdroid::Gravity::CENTER);
    canvas.restore();
}
