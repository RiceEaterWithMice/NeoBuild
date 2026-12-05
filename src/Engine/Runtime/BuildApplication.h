#pragma once

#include "BuildGameSession.h"
#include "BuildGameManifest.h"
#include "../Core/BuildEngine.h"
#include "../Platform/BuildPlatform.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

struct BuildApplicationOptions
{
    std::filesystem::path gameModule;
    BuildWindowOptions window;
    bool enableAudio = true;
    // Mirrors stdout and stderr into the developer console. Ignored for
    // headless runs, which have no console to show it in.
    bool captureStandardStreams = true;
    std::uint64_t maximumFrames = 0;
    double fixedUpdateSeconds = 1.0 / 60.0;
    std::uint32_t maximumCatchUpSteps = 8;
};

class BUILD_ENGINE_API BuildApplication final
{
public:
    BuildApplication() = default;
    ~BuildApplication();

    BuildApplication(const BuildApplication &) = delete;
    BuildApplication &operator=(const BuildApplication &) = delete;

    bool Run(const BuildApplicationOptions &options, std::string *error = nullptr);
    void RequestQuit() noexcept;

    BuildEngine &GetEngine() noexcept;
    const BuildEngine &GetEngine() const noexcept;
    BuildGame *GetGame() noexcept;

private:
    bool Initialize(const BuildApplicationOptions &options, std::string *error);
    int RunMainLoop(const BuildApplicationOptions &options, std::string *error);
    void Shutdown() noexcept;

    BuildEngine engine_;
    BuildGameSession gameSession_;
    bool initialized_ = false;
    bool quitRequested_ = false;
};
