/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/src/egg_game_box.cc
 * @Description: 彩蛋游戏机容器组件（分类卡片网格选择页 + 游戏运行页，界面由代码构建）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#include "egg_game_box.h"

#include "egg_game_grid.h"
#include "egg_key.h"
#include "egg_style.h"
#include "game/2048/egg_2048_game.h"
#include "game/snake/egg_snake_game.h"
#include "game/breakout/egg_breakout_game.h"
#include "game/tetris/egg_tetris_game.h"
#include "game/flappy/egg_flappy_game.h"
#include "game/tictactoe/egg_tictactoe_game.h"
#include "game/gomoku/egg_gomoku_game.h"
#include "game/whack/egg_whack_game.h"
#include "game/minesweeper/egg_minesweeper_game.h"
#include "game/memory/egg_memory_game.h"
#include "game/connect4/egg_connect4_game.h"
#include "game/reversi/egg_reversi_game.h"
#include "game/slider/egg_slider_game.h"
#include "game/match3/egg_match3_game.h"
#include "game/link/egg_link_game.h"
#include "game/spaceshooter/egg_spaceshooter_game.h"
#include "game/frogger/egg_frogger_game.h"
#include "game/pacman/egg_pacman_game.h"
#include "game/racer/egg_racer_game.h"
#include "game/stack/egg_stack_game.h"
#include "game/pianotiles/egg_pianotiles_game.h"
#include "game/dino/egg_dino_game.h"

#include <widget/linearlayout.h>
#include <widget/textview.h>

#include <algorithm>
#include <utility>

DECLARE_WIDGET(EggGameBox);

namespace {

    struct GameEntry {
        EggGameInfo info;
        EggGameBox::GameCreator creator;
    };

    /// @brief 获取小游戏注册表
    std::vector<GameEntry>& gameEntries() {
        static std::vector<GameEntry> entries;
        return entries;
    }

    /// @brief 注册彩蛋库内置小游戏（卡片信息由各游戏类自行提供）
    void registerBuiltinGames() {
        static bool done = false;
        if (done) return;
        done = true;

        EggGameBox::registerGame(Egg2048Game::info(),
            []() -> EggGame* { return new Egg2048Game(); });
        EggGameBox::registerGame(EggSnakeGame::info(),
            []() -> EggGame* { return new EggSnakeGame(); });
        EggGameBox::registerGame(EggBreakoutGame::info(),
            []() -> EggGame* { return new EggBreakoutGame(); });
        EggGameBox::registerGame(EggTetrisGame::info(),
            []() -> EggGame* { return new EggTetrisGame(); });
        EggGameBox::registerGame(EggFlappyGame::info(),
            []() -> EggGame* { return new EggFlappyGame(); });
        EggGameBox::registerGame(EggTicTacToeGame::info(),
            []() -> EggGame* { return new EggTicTacToeGame(); });
        EggGameBox::registerGame(EggGomokuGame::info(),
            []() -> EggGame* { return new EggGomokuGame(); });
        EggGameBox::registerGame(EggWhackGame::info(),
            []() -> EggGame* { return new EggWhackGame(); });
        EggGameBox::registerGame(EggMinesweeperGame::info(),
            []() -> EggGame* { return new EggMinesweeperGame(); });
        EggGameBox::registerGame(EggMemoryGame::info(),
            []() -> EggGame* { return new EggMemoryGame(); });
        EggGameBox::registerGame(EggConnect4Game::info(),
            []() -> EggGame* { return new EggConnect4Game(); });
        EggGameBox::registerGame(EggReversiGame::info(),
            []() -> EggGame* { return new EggReversiGame(); });
        EggGameBox::registerGame(EggSliderGame::info(),
            []() -> EggGame* { return new EggSliderGame(); });
        EggGameBox::registerGame(EggMatch3Game::info(),
            []() -> EggGame* { return new EggMatch3Game(); });
        EggGameBox::registerGame(EggLinkGame::info(),
            []() -> EggGame* { return new EggLinkGame(); });
        EggGameBox::registerGame(EggSpaceShooterGame::info(),
            []() -> EggGame* { return new EggSpaceShooterGame(); });
        EggGameBox::registerGame(EggFroggerGame::info(),
            []() -> EggGame* { return new EggFroggerGame(); });
        EggGameBox::registerGame(EggPacmanGame::info(),
            []() -> EggGame* { return new EggPacmanGame(); });
        EggGameBox::registerGame(EggRacerGame::info(),
            []() -> EggGame* { return new EggRacerGame(); });
        EggGameBox::registerGame(EggStackGame::info(),
            []() -> EggGame* { return new EggStackGame(); });
        EggGameBox::registerGame(EggPianoTilesGame::info(),
            []() -> EggGame* { return new EggPianoTilesGame(); });
        EggGameBox::registerGame(EggDinoGame::info(),
            []() -> EggGame* { return new EggDinoGame(); });

        // 后续新增小游戏：实现 EggGame 子类与其 info() 后在此登记即可
        // EggGameBox::registerGame(XxxGame::info(), []() -> EggGame* { return new XxxGame(); });
    }

} // namespace

EggGameBox::EggGameBox(int w, int h) : cdroid::RelativeLayout(w, h) {
    init();
}

EggGameBox::EggGameBox(cdroid::Context* ctx, const cdroid::AttributeSet& attrs)
    : cdroid::RelativeLayout(ctx, attrs) {
    init();
}

EggGameBox::~EggGameBox() {
    // 当前游戏视图随视图树销毁，这里只清空指针
    mCurrentGame = nullptr;
}

/// @brief 注册小游戏（同名覆盖，按 order 升序排列）
bool EggGameBox::registerGame(const EggGameInfo& info, GameCreator creator) {
    if (info.name.empty() || !creator) return false;

    auto& entries = gameEntries();
    bool found = false;
    for (auto& entry : entries) {
        if (entry.info.name == info.name) {
            entry.info = info;
            entry.creator = std::move(creator);
            found = true;
            break;
        }
    }
    if (!found) {
        GameEntry entry;
        entry.info = info;
        entry.creator = std::move(creator);
        entries.push_back(entry);
    }

    std::sort(entries.begin(), entries.end(), [](const GameEntry& a, const GameEntry& b) {
        if (a.info.order != b.info.order) return a.info.order < b.info.order;
        return a.info.name < b.info.name;
    });
    return true;
}

void EggGameBox::setOnExit(OnExit cb) {
    mOnExit = std::move(cb);
}

int EggGameBox::getGameCount() const {
    return static_cast<int>(mSlots.size());
}

int EggGameBox::getCurrentGameIndex() const {
    if (mInGame) return mCurrentIndex;
    return mGrid ? mGrid->getSelectedIndex() : mCurrentIndex;
}

bool EggGameBox::isInGame() const {
    return mInGame;
}

void EggGameBox::init() {
    registerBuiltinGames();
    buildUI();
}

/// @brief 用代码构建容器界面
void EggGameBox::buildUI() {
    setBackground(egg::style::pageBg());

    mSelectLayer = new RelativeLayout(0, 0);
    mSelectLayer->setBackground(nullptr);
    mSelectLayer->setLayoutParams(new RelativeLayout::LayoutParams(
        LayoutParams::MATCH_PARENT, LayoutParams::MATCH_PARENT));
    addView(mSelectLayer, new RelativeLayout::LayoutParams(
        LayoutParams::MATCH_PARENT, LayoutParams::MATCH_PARENT));
    buildSelectLayer();

    mGameLayer = new RelativeLayout(0, 0);
    mGameLayer->setBackground(nullptr);
    mGameLayer->setVisibility(View::GONE);
    mGameLayer->setLayoutParams(new RelativeLayout::LayoutParams(
        LayoutParams::MATCH_PARENT, LayoutParams::MATCH_PARENT));
    addView(mGameLayer, new RelativeLayout::LayoutParams(
        LayoutParams::MATCH_PARENT, LayoutParams::MATCH_PARENT));
    buildGameLayer();
}

/// @brief 构建游戏选择页（分类标签 + 卡片网格 + 复古游戏机风格）
void EggGameBox::buildSelectLayer() {
    using namespace egg::style;

    const auto& entries = gameEntries();
    mSlots.clear();
    std::vector<EggGameInfo> infos;
    for (const auto& entry : entries) {
        GameSlot slot;
        slot.info = entry.info;
        slot.creator = entry.creator;
        mSlots.push_back(slot);
        infos.push_back(entry.info);
    }

    LinearLayout* console = createBox(LinearLayout::VERTICAL, px(1180), LayoutParams::WRAP_CONTENT);
    console->setBackground(screenBg());
    console->setPadding(px(20), px(14), px(20), px(14));

    // 标题行
    LinearLayout* titleRow = createBox(LinearLayout::HORIZONTAL);
    titleRow->setGravity(Gravity::CENTER_VERTICAL);
    titleRow->addView(createText("RETRO ARCADE", px(40), ARGB_CYAN, "@font/bebas"));
    TextView* titleCn = createText("彩蛋游戏机", px(20), ARGB_TEXT_MUTED, "@font/regular");
    llp(titleCn)->leftMargin = px(18);
    titleRow->addView(titleCn);
    TextView* countText = createText(std::to_string(mSlots.size()) + " GAMES",
        px(18), ARGB_TEXT_DIM, "@font/bebas");
    llp(countText)->leftMargin = px(18);
    titleRow->addView(countText);

    // 标题行撑满控制台，右侧提供触摸退出按钮（无按键产品也能退出彩蛋首页）
    llp(titleRow)->width = LayoutParams::MATCH_PARENT;
    View* spacer = new View(0, 0);
    spacer->setLayoutParams(new LinearLayout::LayoutParams(0, 1, 1.0f));
    titleRow->addView(spacer);
    mExitBtn = createButton("退出", px(110), px(40));
    mExitBtn->setOnClickListener([this](View&) {
        if (mOnExit) mOnExit();
    });
    titleRow->addView(mExitBtn);
    console->addView(titleRow);

    // 分类卡片网格（4 列 x 2 行，每页 8 款；数据全部来自注册表）
    mGrid = new EggGameGrid(0, 0);
    LinearLayout::LayoutParams* gridLp = new LinearLayout::LayoutParams(
        LayoutParams::MATCH_PARENT, px(292));
    gridLp->topMargin = px(6);
    mGrid->setLayoutParams(gridLp);
    mGrid->setGames(infos);
    mGrid->setOnActivate([this](int index) {
        launchGame(index);
    });
    console->addView(mGrid);

    // 机台按键提示
    LinearLayout* hints = createBox(LinearLayout::HORIZONTAL);
    hints->setGravity(Gravity::CENTER_VERTICAL);
    llp(hints)->topMargin = px(10);
    auto addHint = [&](const std::string& keyText, const std::string& label) {
        TextView* cap = createText(keyText, px(15), ARGB_TEXT, "@font/medium",
            LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT, Gravity::CENTER);
        cap->setBackground(keyCapBg());
        cap->setPadding(px(8), px(3), px(8), px(3));
        hints->addView(cap);
        TextView* text = createText(label, px(15), ARGB_TEXT_MUTED, "@font/regular");
        llp(text)->setMargins(px(8), 0, px(18), 0);
        hints->addView(text);
    };
    addHint("TAP", "选分类 / 翻页 / 开始游戏");
    addHint("↑ ↓ ← → / WASD", "移动选择");
    addHint("ENTER", "开始");
    addHint("M", "切换分类");
    addHint("ESC / 右上角", "退出");
    console->addView(hints);

    // 固定控制台宽度（原 WRAP_CONTENT 会按内容收缩，导致网格卡片拥挤、控件重叠）
    RelativeLayout::LayoutParams* consoleLp = new RelativeLayout::LayoutParams(
        px(1180), LayoutParams::WRAP_CONTENT);
    consoleLp->addRule(RelativeLayout::CENTER_IN_PARENT);
    mSelectLayer->addView(console, consoleLp);
}

/// @brief 构建游戏运行层（返回菜单按钮 + 按键提示 + 当前游戏）
void EggGameBox::buildGameLayer() {
    using namespace egg::style;

    mMenuBtn = createButton("返回菜单", px(140), px(46));
    mMenuBtn->setOnClickListener([this](View&) {
        showGameList();
    });
    RelativeLayout::LayoutParams* btnLp = new RelativeLayout::LayoutParams(px(140), px(46));
    btnLp->addRule(RelativeLayout::ALIGN_PARENT_START);
    btnLp->addRule(RelativeLayout::ALIGN_PARENT_TOP);
    btnLp->setMargins(px(24), px(20), 0, 0);
    mGameLayer->addView(mMenuBtn, btnLp);

    TextView* tip = createText("点左上角返回菜单 / ESC", px(14), ARGB_TEXT_DIM, "@font/regular");
    RelativeLayout::LayoutParams* tipLp = new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT);
    tipLp->addRule(RelativeLayout::ALIGN_PARENT_START);
    tipLp->addRule(RelativeLayout::ALIGN_PARENT_TOP);
    tipLp->setMargins(px(32), px(74), 0, 0);
    mGameLayer->addView(tip, tipLp);
}

/// @brief 启动指定游戏
void EggGameBox::launchGame(int index) {
    if (index < 0 || index >= static_cast<int>(mSlots.size())) return;

    mCurrentIndex = index;
    destroyCurrentGame();

    mInGame = true;
    mSelectLayer->setVisibility(View::GONE);
    mGameLayer->setVisibility(View::VISIBLE);
    createCurrentGame();
}

/// @brief 回到游戏选择页
void EggGameBox::showGameList() {
    destroyCurrentGame();
    mInGame = false;
    if (mGameLayer) mGameLayer->setVisibility(View::GONE);
    if (mSelectLayer) mSelectLayer->setVisibility(View::VISIBLE);
}

/// @brief 重新开始当前游戏
void EggGameBox::restartCurrentGame() {
    if (!mInGame) return;
    destroyCurrentGame();
    createCurrentGame();
}

/// @brief 页面按键转发
bool EggGameBox::handleKey(cdroid::KeyEvent& evt) {
    if (!mInGame) {
        if (evt.getAction() != cdroid::KeyEvent::ACTION_DOWN) return false;
        const egg::Key key = egg::keyFromCode(evt.getKeyCode());
        switch (key) {
        case egg::Key::Left:
            if (mGrid) mGrid->moveSelection(-1, 0);
            return true;
        case egg::Key::Right:
            if (mGrid) mGrid->moveSelection(1, 0);
            return true;
        case egg::Key::Up:
            if (mGrid) mGrid->moveSelection(0, -1);
            return true;
        case egg::Key::Down:
            if (mGrid) mGrid->moveSelection(0, 1);
            return true;
        case egg::Key::Confirm:
            if (mGrid) launchGame(mGrid->getSelectedIndex());
            return true;
        case egg::Key::Mode:
            if (mGrid) mGrid->nextCategory();
            return true;
        case egg::Key::Back:
            if (mOnExit) mOnExit();
            return true;
        default:
            return false;
        }
    }

    if (evt.getAction() == cdroid::KeyEvent::ACTION_DOWN
        && egg::keyFromCode(evt.getKeyCode()) == egg::Key::Back) {
        showGameList();
        return true;
    }
    return mCurrentGame != nullptr && mCurrentGame->onKeyEvent(evt);
}

void EggGameBox::destroyCurrentGame() {
    if (mCurrentGame == nullptr) return;
    if (mGameLayer != nullptr) mGameLayer->removeView(mCurrentGame);
    delete mCurrentGame;
    mCurrentGame = nullptr;
}

void EggGameBox::createCurrentGame() {
    if (mGameLayer == nullptr || mCurrentIndex < 0
        || mCurrentIndex >= static_cast<int>(mSlots.size())) return;

    EggGame* game = mSlots[mCurrentIndex].creator();
    if (game == nullptr) return;

    RelativeLayout::LayoutParams* gameLp = new RelativeLayout::LayoutParams(
        LayoutParams::WRAP_CONTENT, LayoutParams::WRAP_CONTENT);
    gameLp->addRule(RelativeLayout::CENTER_IN_PARENT);
    mGameLayer->addView(game, gameLp);
    mCurrentGame = game;
}

/// @brief 在全部内容之上叠加 CRT 扫描线
void EggGameBox::dispatchDraw(cdroid::Canvas& canvas) {
    RelativeLayout::dispatchDraw(canvas);
    egg::style::drawScanlines(canvas, getWidth(), getHeight());
}
