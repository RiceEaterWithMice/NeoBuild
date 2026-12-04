/**
 * @file BuildInputSystem.cpp
 * @brief Tracks pressed and released keys, mouse buttons, pointer movement and quit requests from host events.
 */
#include "BuildInputSystem.h"

static std::size_t BuildInputKeyIndex(BuildKey key) noexcept
{
    return static_cast<std::size_t>(key);
}

void BuildInputSystem::ProcessEvent(const BuildInputEvent &event) noexcept
{
    switch (event.type)
    {
    case BuildInputEventType::Quit:
        quitRequested_ = true;
        break;
    case BuildInputEventType::KeyDown:
    case BuildInputEventType::KeyUp:
    {
        const bool pressed = event.type == BuildInputEventType::KeyDown;
        if (event.scanCode >= 0 && static_cast<std::size_t>(event.scanCode) < ScanCodeCount)
        {
            const std::size_t index = static_cast<std::size_t>(event.scanCode);
            if (pressed && !scanCodesDown_[index]) scanCodesPressed_[index] = true;
            if (!pressed && scanCodesDown_[index]) scanCodesReleased_[index] = true;
            scanCodesDown_[index] = pressed;
        }

        const std::size_t keyIndex = BuildInputKeyIndex(event.key);
        if (event.key != BuildKey::Unknown && keyIndex < KeyCount)
        {
            if (pressed && !keysDown_[keyIndex]) keysPressed_[keyIndex] = true;
            if (!pressed && keysDown_[keyIndex]) keysReleased_[keyIndex] = true;
            keysDown_[keyIndex] = pressed;
        }
        break;
    }
    case BuildInputEventType::FocusLost:
        // The matching key-up events go to the other window, so held keys would stay down.

        keysDown_.fill(false);

        scanCodesDown_.fill(false);

        mouseButtonsDown_.fill(false);
        break;
    case BuildInputEventType::MouseMoved:
        mouseX_ = event.mouseX;
        mouseY_ = event.mouseY;
        mouseDeltaX_ += event.deltaX;
        mouseDeltaY_ += event.deltaY;
        break;
    case BuildInputEventType::MouseButtonDown:
    case BuildInputEventType::MouseButtonUp:
        if (event.mouseButton < MouseButtonCount)
            mouseButtonsDown_[event.mouseButton] = event.type == BuildInputEventType::MouseButtonDown;
        mouseX_ = event.mouseX;
        mouseY_ = event.mouseY;
        break;
    default:
        break;
    }
}

void BuildInputSystem::ResetFrameState() noexcept
{

    scanCodesPressed_.fill(false);

    scanCodesReleased_.fill(false);

    keysPressed_.fill(false);

    keysReleased_.fill(false);
    mouseDeltaX_ = 0;
    mouseDeltaY_ = 0;
}

void BuildInputSystem::ClearState() noexcept
{

    scanCodesDown_.fill(false);

    scanCodesPressed_.fill(false);

    scanCodesReleased_.fill(false);

    keysDown_.fill(false);

    keysPressed_.fill(false);

    keysReleased_.fill(false);

    mouseButtonsDown_.fill(false);
    mouseDeltaX_ = 0;
    mouseDeltaY_ = 0;
}

bool BuildInputSystem::IsKeyDown(BuildKey key) const noexcept
{
    const std::size_t index = BuildInputKeyIndex(key);
    return key != BuildKey::Unknown && index < KeyCount && keysDown_[index];
}

bool BuildInputSystem::WasKeyPressed(BuildKey key) const noexcept
{
    const std::size_t index = BuildInputKeyIndex(key);
    return key != BuildKey::Unknown && index < KeyCount && keysPressed_[index];
}

bool BuildInputSystem::WasKeyReleased(BuildKey key) const noexcept
{
    const std::size_t index = BuildInputKeyIndex(key);
    return key != BuildKey::Unknown && index < KeyCount && keysReleased_[index];
}

bool BuildInputSystem::IsKeyDown(std::int32_t scanCode) const noexcept
{
    return scanCode >= 0 && static_cast<std::size_t>(scanCode) < ScanCodeCount &&
           scanCodesDown_[static_cast<std::size_t>(scanCode)];
}

bool BuildInputSystem::WasKeyPressed(std::int32_t scanCode) const noexcept
{
    return scanCode >= 0 && static_cast<std::size_t>(scanCode) < ScanCodeCount &&
           scanCodesPressed_[static_cast<std::size_t>(scanCode)];
}

bool BuildInputSystem::WasKeyReleased(std::int32_t scanCode) const noexcept
{
    return scanCode >= 0 && static_cast<std::size_t>(scanCode) < ScanCodeCount &&
           scanCodesReleased_[static_cast<std::size_t>(scanCode)];
}

bool BuildInputSystem::IsMouseButtonDown(std::uint8_t button) const noexcept
{
    return button < MouseButtonCount && mouseButtonsDown_[button];
}

std::int32_t BuildInputSystem::GetMouseX() const noexcept { return mouseX_; }
std::int32_t BuildInputSystem::GetMouseY() const noexcept { return mouseY_; }
std::int32_t BuildInputSystem::GetMouseDeltaX() const noexcept { return mouseDeltaX_; }
std::int32_t BuildInputSystem::GetMouseDeltaY() const noexcept { return mouseDeltaY_; }
bool BuildInputSystem::IsQuitRequested() const noexcept { return quitRequested_; }
void BuildInputSystem::ClearQuitRequest() noexcept { quitRequested_ = false; }
