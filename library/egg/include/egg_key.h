/*
 * @Author: Ricken
 * @Email: me@ricken.cn
 * @Date: 2026-12-21
 * @FilePath: /kk_frame/library/egg/include/egg_key.h
 * @Description: 彩蛋库公共按键映射（方向键 / WASD 同时生效）
 * @BugList:
 *
 * Copyright (c) 2026 by Ricken, All Rights Reserved.
 *
**/

#ifndef __EGG_KEY_H__
#define __EGG_KEY_H__

#include <view/keyevent.h>

namespace egg {

    /// @brief 统一按键语义
    enum class Key {
        None,
        Up,
        Down,
        Left,
        Right,
        Confirm,
        Back,
        Mode,       // M：切换模式（人机 / 双人）
        Flag,       // F：插旗（扫雷）
    };

    /// @brief 按键码映射：方向键与 WASD 等价，Enter/Space/DPAD_CENTER 为确认，BACK/ESC 为返回
    inline Key keyFromCode(int keyCode) {
        switch (keyCode) {
        case cdroid::KeyEvent::KEYCODE_DPAD_UP:
        case cdroid::KeyEvent::KEYCODE_W:
            return Key::Up;
        case cdroid::KeyEvent::KEYCODE_DPAD_DOWN:
        case cdroid::KeyEvent::KEYCODE_S:
            return Key::Down;
        case cdroid::KeyEvent::KEYCODE_DPAD_LEFT:
        case cdroid::KeyEvent::KEYCODE_A:
            return Key::Left;
        case cdroid::KeyEvent::KEYCODE_DPAD_RIGHT:
        case cdroid::KeyEvent::KEYCODE_D:
            return Key::Right;
        case cdroid::KeyEvent::KEYCODE_ENTER:
        case cdroid::KeyEvent::KEYCODE_DPAD_CENTER:
        case cdroid::KeyEvent::KEYCODE_SPACE:
            return Key::Confirm;
        case cdroid::KeyEvent::KEYCODE_M:
            return Key::Mode;
        case cdroid::KeyEvent::KEYCODE_F:
            return Key::Flag;
        case cdroid::KeyEvent::KEYCODE_BACK:
        case cdroid::KeyEvent::KEYCODE_ESCAPE:
            return Key::Back;
        default:
            return Key::None;
        }
    }

    /// @brief 只响应按下事件，返回统一按键语义
    inline Key keyFromEvent(const cdroid::KeyEvent& evt) {
        if (evt.getAction() != cdroid::KeyEvent::ACTION_DOWN) return Key::None;
        return keyFromCode(evt.getKeyCode());
    }

} // namespace egg

#endif // !__EGG_KEY_H__
