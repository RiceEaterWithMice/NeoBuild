/**
 * @file BuildInputEvent.h
 * @brief Defines the logical key codes and input events passed from the host to game modules.
 */
#pragma once

#include <cstdint>

// Input keys are expressed in engine-independent names. Platform backends
// translate native key/scancode values before events reach a game module.
/**
 * @brief Maps host keyboard input to the logical key names used by game code.
 */

enum class BuildKey : std::uint8_t
{
    Unknown,
    A, B, C, D, E, F, G, H, I, J, K, L, M,
    N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    Digit0, Digit1, Digit2, Digit3, Digit4,
    Digit5, Digit6, Digit7, Digit8, Digit9,
    Up, Down, Left, Right,
    LeftShift, RightShift,
    LeftControl, RightControl,
    LeftAlt, RightAlt,
    Space, Tab, Enter, KeypadEnter, Escape,
    PageUp, PageDown, Home, End,
    Insert, Delete, Backspace,
    Comma, Period, Minus, Equals, Grave,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
    Count
};

/**
 * @brief Identifies the kind of keyboard, mouse or window event sent to a game module.
 */

enum class BuildInputEventType : std::uint8_t
{
    None,
    Quit,
    WindowResized,
    KeyDown,
    KeyUp,
    TextInput,
    MouseMoved,
    MouseButtonDown,
    MouseButtonUp,
    MouseWheel,
    FocusLost,
    FocusGained
};

/**
 * @brief Stores one translated host input event and the key, button or pointer data it carries.
 */

struct BuildInputEvent
{
    BuildInputEventType type = BuildInputEventType::None;
    std::uint64_t timestamp = 0;
    BuildKey key = BuildKey::Unknown;
    std::int32_t keyCode = 0;
    std::int32_t scanCode = 0;
    std::int32_t mouseX = 0;
    std::int32_t mouseY = 0;
    std::int32_t deltaX = 0;
    std::int32_t deltaY = 0;
    std::int32_t wheelX = 0;
    std::int32_t wheelY = 0;
    std::int32_t width = 0;
    std::int32_t height = 0;
    std::uint8_t mouseButton = 0;
    bool repeat = false;
    char text[32]{};
};
