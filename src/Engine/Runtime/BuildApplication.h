/**
 * @file BuildApplication.h
 * @brief Runs the host application loop and coordinates the active game module.
 */
#pragma once

#include "BuildGameModule.h"
#include "BuildGameManifest.h"
#include "../Core/BuildEngine.h"
#include "../Platform/BuildPlatform.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

/**
 * @brief Stores the build application options data used by this part of NeoBuild.
 */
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

/**
 * @brief Runs the host application loop and coordinates the active game module.
 */
class BUILD_ENGINE_API BuildApplication final
{
public:
    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildApplication() = default;
    /**
     * @brief Releases the resources owned by this object.
     */
    ~BuildApplication();

    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildApplication(const BuildApplication &) = delete;
    BuildApplication &operator=(const BuildApplication &) = delete;

    /**
     * @brief Handles run for this object.
     * @param options Settings that control this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Run(const BuildApplicationOptions &options, std::string *error = nullptr);
    /**
     * @brief Handles request quit for this object.
     */
    void RequestQuit() noexcept;

    /**
     * @brief Returns the current engine.
     * @return Reference to the current engine.
     */
    BuildEngine &GetEngine() noexcept;
    /**
     * @brief Returns the current engine.
     * @return Reference to the current engine.
     */
    const BuildEngine &GetEngine() const noexcept;
    /**
     * @brief Returns the current game.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    BuildGame *GetGame() noexcept;

private:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param options Settings that control this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildApplicationOptions &options, std::string *error);
    /**
     * @brief Handles run main loop for this object.
     * @param options Settings that control this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return The run main loop value.
     */
    int RunMainLoop(const BuildApplicationOptions &options, std::string *error);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;

    BuildEngine engine_;
    BuildGameModule gameModule_;
    bool initialized_ = false;
    bool quitRequested_ = false;
};
