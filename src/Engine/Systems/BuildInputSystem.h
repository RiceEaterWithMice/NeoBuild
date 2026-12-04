/**
 * @file BuildInputSystem.h
 * @brief Tracks input from the host and makes it available to game modules.
 */
#pragma once

#include "../Core/BuildModule.h"
#include "../Core/BuildInputEvent.h"

#include <array>
#include <cstdint>

/**
 * @brief Tracks input from the host and makes it available to game modules.
 */
class BUILD_ENGINE_API BuildInputSystem : public BuildModule
{
public:
    /**
     * @brief Processes event and updates the related state.
     * @param event Input event received from the host.
     */
    void ProcessEvent(const BuildInputEvent &event) noexcept;
    /**
     * @brief Handles reset frame state for this object.
     */
    void ResetFrameState() noexcept;
    /**
     * @brief Clears state and removes its previous state.
     */
    void ClearState() noexcept;

    /**
     * @brief Checks whether key down is true.
     * @param key Key whose state should be checked.
     * @return true when the condition is met; otherwise false.
     */
    bool IsKeyDown(BuildKey key) const noexcept;
    /**
     * @brief Handles was key pressed for this object.
     * @param key Key whose state should be checked.
     * @return true when the operation succeeds; otherwise false.
     */
    bool WasKeyPressed(BuildKey key) const noexcept;
    /**
     * @brief Handles was key released for this object.
     * @param key Key whose state should be checked.
     * @return true when the operation succeeds; otherwise false.
     */
    bool WasKeyReleased(BuildKey key) const noexcept;

    // Raw scancode access is retained for diagnostics and remapping tools.
    /**
     * @brief Checks whether key down is true.
     * @param scanCode The scan code value used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    bool IsKeyDown(std::int32_t scanCode) const noexcept;
    /**
     * @brief Handles was key pressed for this object.
     * @param scanCode The scan code value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool WasKeyPressed(std::int32_t scanCode) const noexcept;
    /**
     * @brief Handles was key released for this object.
     * @param scanCode The scan code value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool WasKeyReleased(std::int32_t scanCode) const noexcept;
    /**
     * @brief Checks whether mouse button down is true.
     * @param button Button whose state should be checked.
     * @return true when the condition is met; otherwise false.
     */
    bool IsMouseButtonDown(std::uint8_t button) const noexcept;

    /**
     * @brief Returns the current mouse x.
     * @return The mouse x value.
     */
    std::int32_t GetMouseX() const noexcept;
    /**
     * @brief Returns the current mouse y.
     * @return The mouse y value.
     */
    std::int32_t GetMouseY() const noexcept;
    /**
     * @brief Returns the current mouse delta x.
     * @return The mouse delta x value.
     */
    std::int32_t GetMouseDeltaX() const noexcept;
    /**
     * @brief Returns the current mouse delta y.
     * @return The mouse delta y value.
     */
    std::int32_t GetMouseDeltaY() const noexcept;
    /**
     * @brief Checks whether quit requested is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsQuitRequested() const noexcept;
    /**
     * @brief Clears quit request and removes its previous state.
     */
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
