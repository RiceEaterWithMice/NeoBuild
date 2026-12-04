/**
 * @file BuildDebugOverlay.h
 * @brief Draws the developer overlay and displays engine performance information.
 */
#pragma once

#include "../Core/BuildExport.h"
#include "../Core/BuildModule.h"
#include "../Core/BuildInputEvent.h"
#include "BuildConsole.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#if defined(BUILD_ENGINE_HAS_IMGUI)
struct ImGuiInputTextCallbackData;
#endif

/**
 * @brief Draws the developer overlay and displays engine performance information.
 */
class BUILD_ENGINE_API BuildDebugOverlay final : public BuildModule
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept override;

    // Returns true when the event belongs to the overlay and should not reach
    // the active game module.
    /**
     * @brief Processes event and updates the related state.
     * @param event Input event received from the host.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ProcessEvent(const BuildInputEvent &event);
    /**
     * @brief Handles prepare frame for this object.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void PrepareFrame(double deltaSeconds) noexcept;
    /**
     * @brief Handles render frame for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RenderFrame();

    /**
     * @brief Checks whether available is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsAvailable() const noexcept;
    /**
     * @brief Checks whether console open is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsConsoleOpen() const noexcept;
    // 0 when fully hidden, 1 when fully dropped down.
    /**
     * @brief Returns the current console slide.
     * @return The console slide value.
     */
    float GetConsoleSlide() const noexcept;
    /**
     * @brief Sets the console open to the value supplied by the caller.
     * @param open The open value used by this operation.
     */
    void SetConsoleOpen(bool open) noexcept;
    /**
     * @brief Handles toggle console for this object.
     */
    void ToggleConsole() noexcept;
    /**
     * @brief Checks whether performance visible is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsPerformanceVisible() const noexcept;
    /**
     * @brief Sets the performance visible to the value supplied by the caller.
     * @param visible The visible value used by this operation.
     */
    void SetPerformanceVisible(bool visible) noexcept;
    /**
     * @brief Handles toggle performance for this object.
     */
    void TogglePerformance() noexcept;

private:
#if defined(BUILD_ENGINE_HAS_IMGUI)
    /**
     * @brief Handles input callback for this object.
     * @param data Data buffer used by this operation.
     * @return The input callback value.
     */
    static int InputCallback(ImGuiInputTextCallbackData *data);
#endif
    /**
     * @brief Draws performance window using the supplied position and size.
     */
    void DrawPerformanceWindow();
    /**
     * @brief Draws console window using the supplied position and size.
     */
    void DrawConsoleWindow();
    /**
     * @brief Handles execute input for this object.
     */
    void ExecuteInput();
    /**
     * @brief Handles complete input for this object.
     */
    void CompleteInput();
    /**
     * @brief Handles browse history for this object.
     * @param direction The direction value used by this operation.
     */
    void BrowseHistory(int direction);

    std::array<float, 120> fpsHistory_{};
    std::size_t fpsHistoryIndex_ = 0;
    std::size_t fpsHistoryCount_ = 0;
    std::array<char, 512> commandBuffer_{};
    std::vector<std::string> commandHistory_;
    std::size_t commandHistoryIndex_ = 0;
    double frameDeltaSeconds_ = 1.0 / 60.0;
    float currentFps_ = 60.0f;
    bool available_ = false;
    bool consoleOpen_ = false;
    bool showPerformance_ = true;
    bool focusCommandInput_ = false;
    bool scrollConsoleToBottom_ = true;
    float consoleSlide_ = 0.0f;
    std::vector<BuildConsoleEntry> logCache_;
    std::uint64_t logCacheRevision_ = 0;
    bool logCacheValid_ = false;
};
