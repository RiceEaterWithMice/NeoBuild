#pragma once
#include "BuildGameModule.h"
#include "../Core/BuildEngine.h"
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

class BUILD_ENGINE_API BuildGameSession final
{
public:
    BuildGameSession() = default;
    ~BuildGameSession();
    BuildGameSession(const BuildGameSession &) = delete;
    BuildGameSession &operator=(const BuildGameSession &) = delete;

    bool Initialize(BuildEngine &engine, const std::filesystem::path &modulePath,
                    const std::filesystem::path &contentDirectory = {},
                    std::string *error = nullptr);
    void Shutdown() noexcept;
    void BeginInputFrame() noexcept;
    void ClearInputState() noexcept;
    void HandleInput(const BuildInputEvent &event, bool overlayConsumed = false);
    bool SetViewport(std::uint32_t x, std::uint32_t y,
                     std::uint32_t width, std::uint32_t height);
    void Update(double deltaSeconds, double fixedUpdateSeconds,
                std::uint32_t maximumCatchUpSteps, std::uint64_t frameNumber,
                bool consoleOpen);
    bool Render(double deltaSeconds, double fixedUpdateSeconds,
                std::uint64_t frameNumber, std::string *error = nullptr);
    bool PlayFromEditorMap(const std::filesystem::path &mapPath,
                           std::string *error = nullptr);
    void RequestQuit() noexcept;
    bool IsQuitRequested() const noexcept;
    bool IsActive() const noexcept;
    BuildEngine *GetEngine() noexcept;
    BuildGame *GetGame() noexcept;
    const BuildGameImports &GetImports() const noexcept;
    const char *GetName() const noexcept;
    const char *GetVersion() const noexcept;

private:
    BuildEngine *engine_ = nullptr;
    BuildGameModule gameModule_;
    double accumulator_ = 0.0;
    bool initialized_ = false;
    bool quitRequested_ = false;
};
