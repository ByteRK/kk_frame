/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/game/spaceshooter/spaceshooter_view.cc
 * @Description: 打飞机 / 太空侵略者游戏控件
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "spaceshooter_view.h"
#include "egg_style.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>
#include <string>

DECLARE_WIDGET(SpaceShooterView);

namespace {

    const float WORLD_W = 520.f;
    const float WORLD_H = 400.f;
    const float ALIEN_W = 28.f;
    const float ALIEN_H = 18.f;
    const float ALIEN_GAP_X = 42.f;
    const float ALIEN_GAP_Y = 30.f;
    const float PLAYER_Y = 374.f;
    const int   ALIENS = SpaceShooterView::ALIEN_ROWS * SpaceShooterView::ALIEN_COLS;

    std::mt19937& randomEngine() {
        static std::mt19937 engine(
            static_cast<unsigned>(std::random_device{}()) ^
            static_cast<unsigned>(std::chrono::steady_clock::now().time_since_epoch().count()));
        return engine;
    }

    float alienX(int col, float formationX) { return formationX + col * ALIEN_GAP_X; }
    float alienY(int row, float formationY) { return formationY + row * ALIEN_GAP_Y; }

} // namespace

SpaceShooterView::SpaceShooterView(int w, int h) : View(w, h) {
    reset();
}

SpaceShooterView::SpaceShooterView(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : View(ctx, attrs) {
    reset();
}

SpaceShooterView::~SpaceShooterView() { }

void SpaceShooterView::notifyState() {
    if (mOnStateChange) mOnStateChange(mScore, mLives, mGameOver ? 1 : 0);
}

void SpaceShooterView::reset() {
    mPlayerX = WORLD_W * 0.5f;
    mMoveDir = 0.f;
    mFireCooldownMs = 0.f;
    mInvulnMs = 0.f;
    mBombTimerMs = 1000.f;
    mFormationX = 99.f;
    mFormationY = 46.f;
    mFormationSpeed = 34.f;
    mFormationDir = 1;
    for (int i = 0; i < ALIENS; ++i) mAlive[i] = true;
    mBullets.clear();
    mBombs.clear();
    mScore = 0;
    mLives = 3;
    mWave = 1;
    mGameOver = false;
    mDragging = false;
    mDragMoved = false;
    notifyState();
    invalidate();
}

void SpaceShooterView::nextWave() {
    ++mWave;
    mFormationX = 99.f;
    mFormationY = 46.f;
    mFormationDir = 1;
    mFormationSpeed = std::min(110.f, 34.f + mWave * 7.f);
    for (int i = 0; i < ALIENS; ++i) mAlive[i] = true;
    mBombs.clear();
    mBombTimerMs = 800.f;
    notifyState();
}

void SpaceShooterView::loseLife() {
    --mLives;
    mInvulnMs = 1200.f;
    if (mLives <= 0) {
        mLives = 0;
        mGameOver = true;
    }
    notifyState();
}

void SpaceShooterView::setMoveDir(int dir) {
    mMoveDir = dir < 0 ? -1.f : (dir > 0 ? 1.f : 0.f);
}

void SpaceShooterView::fire() {
    if (mGameOver || mFireCooldownMs > 0.f) return;
    mBullets.push_back(Bullet{ mPlayerX, PLAYER_Y - 20.f });
    mFireCooldownMs = 220.f;
    invalidate();
}

void SpaceShooterView::step(int deltaMs) {
    if (mGameOver) return;
    const float dt = std::min(0.05f, std::max(0, deltaMs) / 1000.f);
    if (dt <= 0.f) return;

    if (mFireCooldownMs > 0.f) mFireCooldownMs -= deltaMs;
    if (mInvulnMs > 0.f) mInvulnMs -= deltaMs;

    // 玩家左右移动
    mPlayerX = std::max(28.f, std::min(WORLD_W - 28.f, mPlayerX + mMoveDir * 270.f * dt));

    // 外星人编队移动
    bool anyAlive = false;
    float minX = 1e9f, maxX = -1e9f, maxY = -1e9f;
    for (int r = 0; r < ALIEN_ROWS; ++r) {
        for (int c = 0; c < ALIEN_COLS; ++c) {
            if (!mAlive[r * ALIEN_COLS + c]) continue;
            anyAlive = true;
            const float x = alienX(c, mFormationX);
            const float y = alienY(r, mFormationY);
            minX = std::min(minX, x);
            maxX = std::max(maxX, x + ALIEN_W);
            maxY = std::max(maxY, y + ALIEN_H);
        }
    }
    if (!anyAlive) {
        nextWave();
        invalidate();
        return;
    }

    const float speed = std::min(130.f, 30.f + mWave * 6.f + (ALIENS - static_cast<int>(std::count(mAlive, mAlive + ALIENS, false))) * 0.2f);
    mFormationSpeed = speed;
    if (mFormationDir > 0 && maxX + speed * dt > WORLD_W - 10.f) {
        mFormationDir = -1;
        mFormationY += 12.f;
    } else if (mFormationDir < 0 && minX - speed * dt < 10.f) {
        mFormationDir = 1;
        mFormationY += 12.f;
    }
    mFormationX += mFormationDir * speed * dt;

    if (maxY >= PLAYER_Y - 18.f) {
        mGameOver = true;
        notifyState();
        invalidate();
        return;
    }

    // 玩家子弹
    for (auto& b : mBullets) b.y -= 430.f * dt;
    bool changed = false;
    for (size_t i = 0; i < mBullets.size();) {
        bool hit = false;
        for (int r = 0; r < ALIEN_ROWS && !hit; ++r) {
            for (int c = 0; c < ALIEN_COLS && !hit; ++c) {
                if (!mAlive[r * ALIEN_COLS + c]) continue;
                const float ax = alienX(c, mFormationX);
                const float ay = alienY(r, mFormationY);
                if (mBullets[i].x >= ax && mBullets[i].x <= ax + ALIEN_W
                    && mBullets[i].y >= ay && mBullets[i].y <= ay + ALIEN_H) {
                    mAlive[r * ALIEN_COLS + c] = false;
                    mScore += 10;
                    changed = true;
                    hit = true;
                }
            }
        }
        if (hit || mBullets[i].y < -10.f) mBullets.erase(mBullets.begin() + i);
        else ++i;
    }

    // 外星人炸弹
    mBombTimerMs -= deltaMs;
    if (mBombTimerMs <= 0.f) {
        std::vector<int> aliveIdx;
        for (int i = 0; i < ALIENS; ++i)
            if (mAlive[i]) aliveIdx.push_back(i);
        if (!aliveIdx.empty()) {
            std::uniform_int_distribution<size_t> dist(0, aliveIdx.size() - 1);
            const int idx = aliveIdx[dist(randomEngine())];
            const int r = idx / ALIEN_COLS, c = idx % ALIEN_COLS;
            mBombs.push_back(Bomb{ alienX(c, mFormationX) + ALIEN_W * 0.5f,
                alienY(r, mFormationY) + ALIEN_H });
        }
        mBombTimerMs = std::max(260.f, 950.f - mWave * 70.f);
        std::uniform_real_distribution<float> jitter(-160.f, 160.f);
        mBombTimerMs = std::max(220.f, mBombTimerMs + jitter(randomEngine()));
    }
    for (auto& b : mBombs) b.y += 170.f * dt;
    bool playerHit = false;
    for (size_t i = 0; i < mBombs.size();) {
        if (mInvulnMs <= 0.f && mBombs[i].x >= mPlayerX - 20.f
            && mBombs[i].x <= mPlayerX + 20.f && mBombs[i].y >= PLAYER_Y - 14.f
            && mBombs[i].y <= PLAYER_Y + 12.f) {
            playerHit = true;
            break;
        }
        if (mBombs[i].y > WORLD_H + 10.f) mBombs.erase(mBombs.begin() + i);
        else ++i;
    }
    if (playerHit) {
        mBombs.clear();
        loseLife();
        if (mGameOver) {
            invalidate();
            return;
        }
    }

    // 检查是否清屏
    bool hasAlien = false;
    for (int i = 0; i < ALIENS; ++i)
        if (mAlive[i]) { hasAlien = true; break; }
    if (!hasAlien) nextWave();

    if (changed) notifyState();
    invalidate();
}

bool SpaceShooterView::onTouchEvent(cdroid::MotionEvent& evt) {
    const double scale = std::min(getWidth() / static_cast<double>(WORLD_W),
        getHeight() / static_cast<double>(WORLD_H));
    if (scale <= 0.0) return true;
    const double offX = (getWidth() - WORLD_W * scale) / 2.0;
    const double offY = (getHeight() - WORLD_H * scale) / 2.0;
    const float wx = static_cast<float>((evt.getX() - offX) / scale);

    switch (evt.getAction()) {
    case cdroid::MotionEvent::ACTION_DOWN:
        if (mGameOver) {
            reset();
            return true;
        }
        mDragging = true;
        mDragMoved = false;
        mDownX = wx;
        return true;
    case cdroid::MotionEvent::ACTION_MOVE:
        if (mDragging) {
            if (std::fabs(wx - mDownX) > 10.f) mDragMoved = true;
            mPlayerX = std::max(28.f, std::min(WORLD_W - 28.f, wx));
            invalidate();
        }
        return true;
    case cdroid::MotionEvent::ACTION_UP:
        if (mDragging && !mDragMoved) fire();
        mDragging = false;
        return true;
    case cdroid::MotionEvent::ACTION_CANCEL:
        mDragging = false;
        return true;
    default:
        return true;
    }
}

void SpaceShooterView::onDraw(cdroid::Canvas& canvas) {
    using namespace egg::style;

    const int width = getWidth();
    const int height = getHeight();
    if (width <= 0 || height <= 0) return;
    const double scale = std::min(width / static_cast<double>(WORLD_W),
        height / static_cast<double>(WORLD_H));
    const double offX = (width - WORLD_W * scale) / 2.0;
    const double offY = (height - WORLD_H * scale) / 2.0;

    canvas.save();
    canvas.translate(offX, offY);
    canvas.scale(scale, scale);

    canvas.rectangle(0, 0, static_cast<int>(WORLD_W), static_cast<int>(WORLD_H));
    canvas.set_color(ARGB_BG_TOP);
    canvas.fill();

    // 星空
    static const float stars[][2] = {
        { 40, 30 }, { 120, 80 }, { 220, 40 }, { 320, 90 }, { 430, 50 },
        { 490, 140 }, { 70, 170 }, { 250, 150 }, { 380, 190 }, { 160, 230 },
    };
    canvas.set_color(ARGB_GRID);
    for (const auto& s : stars) {
        canvas.begin_new_path();
        canvas.arc(s[0], s[1], 1.6, 0, 2.0 * M_PI);
        canvas.fill();
    }

    // 外星人
    static const uint32_t rowColors[ALIEN_ROWS] = {
        ARGB_PINK, ARGB_YELLOW, ARGB_CYAN, ARGB_GREEN, ARGB_PURPLE,
    };
    for (int r = 0; r < ALIEN_ROWS; ++r) {
        for (int c = 0; c < ALIEN_COLS; ++c) {
            if (!mAlive[r * ALIEN_COLS + c]) continue;
            const double x = alienX(c, mFormationX);
            const double y = alienY(r, mFormationY);
            drawRoundRect(canvas, x, y, ALIEN_W, ALIEN_H, 4.0);
            canvas.set_color(rowColors[r % ALIEN_ROWS]);
            canvas.fill();
            canvas.set_color(ARGB_BUTTON_TEXT);
            canvas.begin_new_path();
            canvas.arc(x + ALIEN_W * 0.32, y + ALIEN_H * 0.42, 2.6, 0, 2.0 * M_PI);
            canvas.arc(x + ALIEN_W * 0.68, y + ALIEN_H * 0.42, 2.6, 0, 2.0 * M_PI);
            canvas.fill();
        }
    }

    // 玩家子弹
    canvas.set_color(ARGB_YELLOW);
    for (const auto& b : mBullets) {
        canvas.rectangle(static_cast<int>(b.x - 2), static_cast<int>(b.y - 10), 4, 12);
        canvas.fill();
    }

    // 外星人炸弹
    canvas.set_color(ARGB_PINK);
    for (const auto& b : mBombs) {
        canvas.begin_new_path();
        canvas.arc(b.x, b.y, 4.0, 0, 2.0 * M_PI);
        canvas.fill();
    }

    // 玩家飞船
    const bool blink = mInvulnMs > 0.f && (static_cast<int>(mInvulnMs / 100) % 2 == 0);
    if (!blink) {
        canvas.begin_new_path();
        canvas.move_to(mPlayerX, PLAYER_Y - 18.0);
        canvas.line_to(mPlayerX - 22.0, PLAYER_Y + 12.0);
        canvas.line_to(mPlayerX - 8.0, PLAYER_Y + 12.0);
        canvas.line_to(mPlayerX - 8.0, PLAYER_Y + 18.0);
        canvas.line_to(mPlayerX + 8.0, PLAYER_Y + 18.0);
        canvas.line_to(mPlayerX + 8.0, PLAYER_Y + 12.0);
        canvas.line_to(mPlayerX + 22.0, PLAYER_Y + 12.0);
        canvas.close_path();
        canvas.set_color(ARGB_CYAN);
        canvas.fill_preserve();
        canvas.set_color(ARGB_BORDER_BRIGHT);
        canvas.set_line_width(1.5);
        canvas.stroke();
    }

    drawText(canvas, "WAVE " + std::to_string(mWave), 12, 8, 200, 22, 16,
        ARGB_TEXT_MUTED, "@font/bebas", Gravity::START | Gravity::CENTER_VERTICAL);

    if (mGameOver) {
        drawOverlay(canvas, 0, 0, WORLD_W, WORLD_H, "GAME OVER", "点击 / 回车 重新开始");
    }

    canvas.restore();
}
