/**
 * @file BuildPlatform.h
 * @brief Defines the host window, input event, graphics context and file path services.
 */
#pragma once

#include "../Core/BuildModule.h"
#include "../Core/BuildInputEvent.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

/**
 * @brief Identifies the processor architecture reported by the host platform.
 */

enum class BuildPlatformArchitecture : std::uint8_t
{
    Unknown,
    X86,
    X64,
    Arm32,
    Arm64
};

/**
 * @brief Identifies the operating system reported by the host platform.
 */

enum class BuildPlatformOperatingSystem : std::uint8_t
{
    Unknown,
    Windows,
    MacOS,
    Linux,
    FreeBSD,
    OpenBSD,
    NetBSD,
    DragonFlyBSD,
    Unix
};

/**
 * @brief Stores the title, size and window mode used when the host creates its window.
 */

struct BuildWindowOptions
{
    std::string title = "BuildEngine";
    std::uint32_t width = 1280;
    std::uint32_t height = 720;
    bool headless = false;
    bool resizable = true;
    bool verticalSync = true;
    bool highDpi = true;
};

/**
 * @brief Owns the host window and graphics context and translates platform events into BuildInputEvent values.
 */

class BUILD_ENGINE_API BuildPlatform : public BuildModule
{
public:
    ~BuildPlatform() override;

    /**
     * @brief Starts the host platform services and prepares the event and window state.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Closes the window and graphics context and releases platform resources.
     */

    void Shutdown() noexcept override;

    /**
     * @brief Creates the host window and graphics context using the supplied size and display options.
     * @param options Settings that control this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    bool CreateWindow(const BuildWindowOptions &options, std::string *error = nullptr);
    /**
     * @brief Closes the host window and releases its graphics context.
     */

    void DestroyWindow() noexcept;
    /**
     * @brief Reads pending host events and converts them to BuildInputEvent values.
     * @return true when the operation succeeds; otherwise false.
     */

    bool PollEvents(std::vector<BuildInputEvent> &events);
    /**
     * @brief Presents the completed frame to the host window.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Present();
    /**
     * @brief Makes this platform's graphics context current on the calling thread.
     * @return true when the operation succeeds; otherwise false.
     */

    bool MakeGraphicsContextCurrent();
    /**
     * @brief Captures or releases the mouse for the active game or editor view.
     * @return true when the operation succeeds; otherwise false.
     */

    bool SetMouseCapture(bool captured);

    bool HasWindow() const noexcept;
    bool IsHeadless() const noexcept;
    bool IsRunning() const noexcept;
    void RequestQuit() noexcept;
    void *GetNativeWindow() const noexcept;
    void *GetGraphicsContext() const noexcept;
    std::uint32_t GetWindowWidth() const noexcept;
    std::uint32_t GetWindowHeight() const noexcept;

    /**
     * @brief Sets the folder used to resolve game data paths.
     * @param path File path used by this operation.
     */

    void SetGameContentDirectory(const std::filesystem::path &path);
    std::filesystem::path GetGameContentDirectory() const;
    std::filesystem::path GetBasePath() const;
    /**
     * @brief Resolves a relative game data path against the configured content and base folders.
     * @param path File path used by this operation.
     */

    std::filesystem::path ResolvePath(const std::filesystem::path &path) const;
    std::chrono::steady_clock::time_point Now() const noexcept;
    static bool SupportsWindowing() noexcept;
    static BuildPlatformArchitecture GetArchitecture() noexcept;
    static BuildPlatformOperatingSystem GetOperatingSystem() noexcept;
    static const char *GetArchitectureName() noexcept;
    static const char *GetOperatingSystemName() noexcept;
    static std::uint32_t GetPointerWidth() noexcept;

private:
    std::filesystem::path basePath_;
    std::filesystem::path gameContentDirectory_;
    void *window_ = nullptr;
    void *graphicsContext_ = nullptr;
    std::uint32_t windowWidth_ = 0;
    std::uint32_t windowHeight_ = 0;
    bool headless_ = true;
    bool running_ = false;
    bool mouseCaptured_ = false;
    bool hasFocus_ = true;
#if defined(BUILD_ENGINE_HAS_SDL2)
    bool ownsSdl_ = false;
#endif
};
