#pragma once

#include "../Core/BuildModule.h"
#include "../Core/BuildInputEvent.h"

#include <array>
#include <cstdint>

class BUILD_ENGINE_API BuildInputSystem : public BuildModule
{
public:
    void ProcessEvent(const BuildInputEvent &event) noexcept;
    void ResetFrameState() noexcept;
    void ClearState() noexcept;

    bool IsKeyDown(BuildKey key) const noexcept;
    bool WasKeyPressed(BuildKey key) const noexcept;
    bool WasKeyReleased(BuildKey key) const noexcept;

    // Raw scancode access is retained for diagnostics and remapping tools.
    bool IsKeyDown(std::int32_t scanCode) const noexcept;
    bool WasKeyPressed(std::int32_t scanCode) const noexcept;
    bool WasKeyReleased(std::int32_t scanCode) const noexcept;
    bool IsMouseButtonDown(std::uint8_t button) const noexcept;

    std::int32_t GetMouseX() const noexcept;
    std::int32_t GetMouseY() const noexcept;
    std::int32_t GetMouseDeltaX() const noexcept;
    std::int32_t GetMouseDeltaY() const noexcept;
    bool IsQuitRequested() const noexcept;
    void ClearQuitRequest() noexcept;

private:
    static constexpr std::size_t ScanCodeCount = 512;
    static constexpr std::size_t KeyCount = static_cast<std::size_t>(BuildKey::Count);
    static constexpr std::size_t MouseButtonCount = 8;

    std::array<bool, ScanCodeCount> scanCodesDown_{};
    std::array<bool, ScanCodeCount> scanCodesPressed_{};
    std::array<bool, ScanCodeCount> scanCodesReleased_{};
    std::array<bool, KeyCount> keysDown_{};
    std::array<bool, KeyCount> keysPressed_{};
    std::array<bool, KeyCount> keysReleased_{};
    std::array<bool, MouseButtonCount> mouseButtonsDown_{};
    std::int32_t mouseX_ = 0;
    std::int32_t mouseY_ = 0;
    std::int32_t mouseDeltaX_ = 0;
    std::int32_t mouseDeltaY_ = 0;
    bool quitRequested_ = false;
};
