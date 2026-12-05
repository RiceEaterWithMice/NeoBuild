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

struct ImGuiContext;

#if defined(BUILD_ENGINE_HAS_IMGUI)
struct ImGuiInputTextCallbackData;
#endif

class BUILD_ENGINE_API BuildDebugOverlay final : public BuildModule
{
public:
    bool Initialize(const BuildEngineImports &imports) override;
    void Shutdown() noexcept override;
    void SetHostContext(ImGuiContext *context) noexcept;
    void SetConsoleEnabled(bool enabled) noexcept;

    // Returns true when the event belongs to the overlay and should not reach
    // the active game module.
    bool ProcessEvent(const BuildInputEvent &event);
    void PrepareFrame(double deltaSeconds) noexcept;
    bool RenderFrame();
    bool BeginHostFrame();
    bool RenderHostFrame();

    bool IsAvailable() const noexcept;
    bool IsHostFrameOwner() const noexcept;
    bool IsConsoleOpen() const noexcept;
    // 0 when fully hidden, 1 when fully dropped down.
    float GetConsoleSlide() const noexcept;
    void SetConsoleOpen(bool open) noexcept;
    void ToggleConsole() noexcept;
    bool IsPerformanceVisible() const noexcept;
    void SetPerformanceVisible(bool visible) noexcept;
    void TogglePerformance() noexcept;

private:
#if defined(BUILD_ENGINE_HAS_IMGUI)
    static int InputCallback(ImGuiInputTextCallbackData *data);
    ImGuiContext *imguiContext_ = nullptr;
    ImGuiContext *hostContext_ = nullptr;
    bool ownsImGuiContext_ = false;
    bool ownsRenderer_ = false;
    bool sharedHostContext_ = false;
#endif
    void DrawPerformanceWindow();
    void DrawConsoleWindow();
    void ExecuteInput();
    void CompleteInput();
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
    bool consoleEnabled_ = true;
    bool consoleOpen_ = false;
    bool showPerformance_ = true;
    bool focusCommandInput_ = false;
    bool scrollConsoleToBottom_ = true;
    float consoleSlide_ = 0.0f;
    std::vector<BuildConsoleEntry> logCache_;
    std::uint64_t logCacheRevision_ = 0;
    bool logCacheValid_ = false;
};
