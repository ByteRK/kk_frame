/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/pacman/pacman_view.cc
 * @Description: 吃豆人游戏控件（吃光豆子，躲避幽灵）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "pacman_view.h"
#include "egg_style.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <random>

DECLARE_WIDGET(PacmanView);

namespace {

    const char* kMaze[PacmanView::MAZE_H] = {
        "###################",
        "#o#.....#........o#",
        "#.#.#.#.#.#######.#",
        "#.#.#.............#",
        "#.#.#.#######.###.#",
        "#.....#.......#...#",
        "###.#.#.###.#.#.#.#",
        "#...#...#.....#...#",
        "#.###.#.#.#####.#.#",
        "#...#.#.#.........#",
        "#.#.#.#.#######.#.#",
        "#.#.#.....#...#...#",
        "#.#.#.###.#.#.###.#",
        "#.#.....#.....#...#",
        "#######.#####.#.#.#",
        "#.....#.....#.#.#.#",
        "#.###.#.#.#.#.###.#",
        "#.............#...#",
        "#.###.#######.#.#.#",
        "#o..............#o#",
        "###################",
    };

    const int DR[4] = { -1, 0, 1, 0 };
    const int DC[4] = { 0, 1, 0, -1 };
    const float PLAYER_STEP_MS = 150.f;
    const float GHOST_STEP_MS = 190.f;
    const float FRIGHT_STEP_MS = 250.f;
    const float FRIGHT_DURATION_MS = 6000.f;

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

} // namespace

PacmanView::PacmanView(int w, int h) : View(w, h) {
    reset();
}

PacmanView::PacmanView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

PacmanView::~PacmanView() { }

void PacmanView::notifyState() {
    if (mOnStateChange) mOnStateChange(mScore, mLives, mResult);
}

bool PacmanView::isWall(int r, int c) const {
    if (r < 0 || r >= MAZE_H || c < 0 || c >= MAZE_W) return true;
    return mMap[r][c] == '#';
}

void PacmanView::resetPositions() {
    mPlayerR = 19;
    mPlayerC = 9;
    mPlayerDir = DIR_LEFT;
    mWantDir = DIR_LEFT;
    mPlayerAcc = 0.f;
    mFrightMs = 0.f;
    mEatCombo = 0;

    static const int spawns[GHOSTS][2] = { { 9, 9 }, { 9, 13 }, { 11, 7 }, { 11, 13 } };
    for (int i = 0; i < GHOSTS; ++i) {
        mGhosts[i].r = spawns[i][0];
        mGhosts[i].c = spawns[i][1];
        mGhosts[i].spawnR = spawns[i][0];
        mGhosts[i].spawnC = spawns[i][1];
        mGhosts[i].dir = (i < 2) ? DIR_DOWN : DIR_UP;
        mGhosts[i].acc = 0.f;
    }
}

void PacmanView::reset() {
    for (int r = 0; r < MAZE_H; ++r)
        for (int c = 0; c < MAZE_W; ++c)
            mMap[r][c] = kMaze[r][c];

    mPelletsLeft = 0;
    for (int r = 0; r < MAZE_H; ++r)
        for (int c = 0; c < MAZE_W; ++c)
            if (mMap[r][c] == '.' || mMap[r][c] == 'o') ++mPelletsLeft;

    mScore = 0;
    mLives = 3;
    mResult = 0;
    mAnimMs = 0.f;
    mTracking = false;
    resetPositions();
    notifyState();
    invalidate();
}

void PacmanView::setDir(int dir) {
    if (dir < 0 || dir > 3) return;
    mWantDir = dir;
    // 反方向允许立即掉头
    if (dir == (mPlayerDir + 2) % 4) mPlayerDir = dir;
}

void PacmanView::playerStep() {
    if (mResult != 0) return;
    if (!isWall(mPlayerR + DR[mWantDir], mPlayerC + DC[mWantDir]))
        mPlayerDir = mWantDir;

    const int nr = mPlayerR + DR[mPlayerDir];
    const int nc = mPlayerC + DC[mPlayerDir];
    if (isWall(nr, nc)) return;

    mPlayerR = nr;
    mPlayerC = nc;
    char& cell = mMap[nr][nc];
    if (cell == '.') {
        cell = ' ';
        --mPelletsLeft;
        mScore += 10;
    } else if (cell == 'o') {
        cell = ' ';
        --mPelletsLeft;
        mScore += 50;
        mFrightMs = FRIGHT_DURATION_MS;
        mEatCombo = 0;
    }
    if (mPelletsLeft <= 0) {
        mPelletsLeft = 0;
        mResult = 1;
        notifyState();
        invalidate();
        return;
    }
    checkCollisions();
    notifyState();
}

void PacmanView::ghostStep(Ghost& g) {
    const int opp = (g.dir + 2) % 4;
    int choices[4];
    int n = 0;
    for (int d = 0; d < 4; ++d) {
        if (d == opp) continue;
        if (isWall(g.r + DR[d], g.c + DC[d])) continue;
        choices[n++] = d;
    }
    if (n == 0) {
        for (int d = 0; d < 4; ++d) {
            if (isWall(g.r + DR[d], g.c + DC[d])) continue;
            choices[n++] = d;
        }
    }
    if (n == 0) return;

    int best = choices[randomEngine()() % n];
    if (mFrightMs <= 0.f) {
        if (randomEngine()() % 100 >= 12) {
            int bestDist = 1000000;
            for (int i = 0; i < n; ++i) {
                const int d = choices[i];
                const int nr = g.r + DR[d];
                const int nc = g.c + DC[d];
                const int dist = std::abs(nr - mPlayerR) + std::abs(nc - mPlayerC);
                if (dist < bestDist) {
                    bestDist = dist;
                    best = d;
                }
            }
        }
    }
    g.dir = best;
    g.r += DR[best];
    g.c += DC[best];
}

void PacmanView::checkCollisions() {
    if (mResult != 0) return;
    for (auto& g : mGhosts) {
        if (g.r != mPlayerR || g.c != mPlayerC) continue;
        if (mFrightMs > 0.f) {
            ++mEatCombo;
            mScore += 200 * mEatCombo;
            g.r = g.spawnR;
            g.c = g.spawnC;
            g.acc = 0.f;
            g.dir = DIR_DOWN;
            notifyState();
        } else {
            --mLives;
            if (mLives <= 0) {
                mLives = 0;
                mResult = 2;
                notifyState();
                invalidate();
                return;
            }
            resetPositions();
            notifyState();
            return;
        }
    }
}

void PacmanView::step(int deltaMs) {
    if (mResult != 0) return;
    const int ms = std::max(0, deltaMs);
    if (ms <= 0) return;
    mAnimMs += ms;

    if (mFrightMs > 0.f) {
        mFrightMs -= ms;
        if (mFrightMs <= 0.f) {
            mFrightMs = 0.f;
            mEatCombo = 0;
        }
    }

    mPlayerAcc += ms;
    while (mPlayerAcc >= PLAYER_STEP_MS && mResult == 0) {
        mPlayerAcc -= PLAYER_STEP_MS;
        playerStep();
    }
    if (mResult != 0) {
        invalidate();
        return;
    }

    const float ghostInterval = (mFrightMs > 0.f) ? FRIGHT_STEP_MS : GHOST_STEP_MS;
    for (auto& g : mGhosts) {
        g.acc += ms;
        while (g.acc >= ghostInterval && mResult == 0) {
            g.acc -= ghostInterval;
            ghostStep(g);
            checkCollisions();
            if (mResult != 0) break;
        }
        if (mResult != 0) break;
    }
    invalidate();
}

bool PacmanView::onTouchEvent(cdroid::MotionEvent& evt) {
    switch (evt.getAction()) {
    case cdroid::MotionEvent::ACTION_DOWN:
        mDownX = evt.getX();
        mDownY = evt.getY();
        mTracking = true;
        return true;
    case cdroid::MotionEvent::ACTION_UP: {
        if (!mTracking) return true;
        mTracking = false;
        if (mResult != 0) {
            reset();
            return true;
        }
        const float dx = evt.getX() - mDownX;
        const float dy = evt.getY() - mDownY;
        const double side = std::min(getWidth(), getHeight());
        const float threshold = std::max(16.f, static_cast<float>(side) * 0.05f);
        if (std::fabs(dx) < threshold && std::fabs(dy) < threshold) return true;
        if (std::fabs(dx) > std::fabs(dy)) setDir(dx > 0 ? DIR_RIGHT : DIR_LEFT);
        else setDir(dy > 0 ? DIR_DOWN : DIR_UP);
        return true;
    }
    case cdroid::MotionEvent::ACTION_CANCEL:
        mTracking = false;
        return true;
    default:
        return true;
    }
}

void PacmanView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const int width = getWidth();
    const int height = getHeight();
    const double scale = std::min(width / 420.0, height / 420.0);
    if (scale <= 0.0) return;
    const double offX = (width - 420.0 * scale) / 2.0;
    const double offY = (height - 420.0 * scale) / 2.0;

    canvas.save();
    canvas.translate(offX, offY);
    canvas.scale(scale, scale);

    canvas.rectangle(0, 0, 420, 420);
    canvas.set_color(ARGB_BG_TOP);
    canvas.fill();

    const double cell = 20.0;
    const double gx = 20.0;

    for (int r = 0; r < MAZE_H; ++r) {
        for (int c = 0; c < MAZE_W; ++c) {
            const double x = gx + c * cell;
            const double y = r * cell;
            const char v = mMap[r][c];
            if (v == '#') {
                drawRoundRect(canvas, x + 1.0, y + 1.0, cell - 2.0, cell - 2.0, 4.0);
                canvas.set_color(ARGB_GRID);
                canvas.fill();
            } else if (v == '.') {
                canvas.begin_new_path();
                canvas.arc(x + cell * 0.5, y + cell * 0.5, 2.2, 0, 2.0 * M_PI);
                canvas.set_color(ARGB_TEXT_MUTED);
                canvas.fill();
            } else if (v == 'o') {
                canvas.begin_new_path();
                canvas.arc(x + cell * 0.5, y + cell * 0.5, 5.4, 0, 2.0 * M_PI);
                canvas.set_color(ARGB_YELLOW);
                canvas.fill();
            }
        }
    }

    // 幽灵
    static const uint32_t kGhostColors[GHOSTS] = {
        ARGB_PINK, ARGB_CYAN, ARGB_ORANGE, ARGB_PURPLE,
    };
    const bool frightBlink = mFrightMs > 0.f && mFrightMs < 1500.f
        && (static_cast<int>(mAnimMs / 150.f) % 2 == 0);
    for (int i = 0; i < GHOSTS; ++i) {
        const Ghost& g = mGhosts[i];
        const double cx = gx + (g.c + 0.5) * cell;
        const double cy = (g.r + 0.5) * cell;
        const double body = 15.0;
        drawRoundRect(canvas, cx - body * 0.5, cy - body * 0.5, body, body, 6.0);
        uint32_t color = kGhostColors[i];
        if (mFrightMs > 0.f) color = frightBlink ? ARGB_TEXT : ARGB_BLUE;
        canvas.set_color(color);
        canvas.fill();
        // 眼睛
        canvas.set_color(ARGB_TEXT);
        canvas.begin_new_path();
        canvas.arc(cx - 3.2, cy - 1.8, 2.8, 0, 2.0 * M_PI);
        canvas.arc(cx + 3.2, cy - 1.8, 2.8, 0, 2.0 * M_PI);
        canvas.fill();
        canvas.set_color(ARGB_BUTTON_TEXT);
        canvas.begin_new_path();
        canvas.arc(cx - 3.2 + DC[g.dir] * 0.8, cy - 1.8 + DR[g.dir] * 0.8, 1.3, 0, 2.0 * M_PI);
        canvas.arc(cx + 3.2 + DC[g.dir] * 0.8, cy - 1.8 + DR[g.dir] * 0.8, 1.3, 0, 2.0 * M_PI);
        canvas.fill();
    }

    // 吃豆人
    const double px = gx + (mPlayerC + 0.5) * cell;
    const double py = (mPlayerR + 0.5) * cell;
    const double mouth = 0.12 + 0.26 * std::fabs(std::sin(mAnimMs / 70.f));
    static const double kDirAngles[4] = { -M_PI / 2.0, 0.0, M_PI / 2.0, M_PI };
    const double ang = kDirAngles[mPlayerDir];
    canvas.begin_new_path();
    canvas.arc(px, py, 8.2, ang + mouth, ang + 2.0 * M_PI - mouth);
    canvas.line_to(px, py);
    canvas.close_path();
    canvas.set_color(ARGB_YELLOW);
    canvas.fill();

    if (mResult != 0) {
        drawOverlay(canvas, 0, 0, 420, 420,
            mResult == 1 ? "YOU WIN" : "GAME OVER",
            "点击 / 回车 重新开始");
    }

    canvas.restore();
}
