/**
 * @file BuildPlatform.h
 * @brief Provides the window, input and operating-system services used by the host.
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
 * @brief Lists the values used for build platform architecture.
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
 * @brief Lists the values used for build platform operating system.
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
 * @brief Stores the build window options data used by this part of NeoBuild.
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
 * @brief Provides the window, input and operating-system services used by the host.
 */
class BUILD_ENGINE_API BuildPlatform : public BuildModule
{
public:
    /**
     * @brief Releases the resources owned by this object.
     */
    ~BuildPlatform() override;

    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports The imports value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept override;

    /**
     * @brief Creates a new window and returns it to the caller.
     * @param options Settings that control this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool CreateWindow(const BuildWindowOptions &options, std::string *error = nullptr);
    /**
     * @brief Handles destroy window for this object.
     */
    void DestroyWindow() noexcept;
    /**
     * @brief Handles poll events for this object.
     * @param events The events value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool PollEvents(std::vector<BuildInputEvent> &events);
    /**
     * @brief Handles present for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Present();
    /**
     * @brief Handles make graphics context current for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool MakeGraphicsContextCurrent();
    /**
     * @brief Sets whether the game should capture the mouse.
     * @param captured The captured value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetMouseCapture(bool captured);

    /**
     * @brief Checks whether this object has window.
     * @return true when the condition is met; otherwise false.
     */
    bool HasWindow() const noexcept;
    /**
     * @brief Checks whether headless is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsHeadless() const noexcept;
    /**
     * @brief Checks whether running is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsRunning() const noexcept;
    /**
     * @brief Handles request quit for this object.
     */
    void RequestQuit() noexcept;
    /**
     * @brief Returns the current native window.
     */
    void *GetNativeWindow() const noexcept;
    /**
     * @brief Returns the current graphics context.
     */
    void *GetGraphicsContext() const noexcept;
    /**
     * @brief Returns the current window width.
     * @return The window width value.
     */
    std::uint32_t GetWindowWidth() const noexcept;
    /**
     * @brief Returns the current window height.
     * @return The window height value.
     */
    std::uint32_t GetWindowHeight() const noexcept;

    /**
     * @brief Sets the game content directory to the value supplied by the caller.
     * @param path File path used by this operation.
     */
    void SetGameContentDirectory(const std::filesystem::path &path);
    /**
     * @brief Returns the current game content directory.
     * @return The game content directory value.
     */
    std::filesystem::path GetGameContentDirectory() const;
    /**
     * @brief Returns the current base path.
     * @return The base path value.
     */
    std::filesystem::path GetBasePath() const;
    /**
     * @brief Handles resolve path for this object.
     * @param path File path used by this operation.
     * @return The resolve path value.
     */
    std::filesystem::path ResolvePath(const std::filesystem::path &path) const;
    /**
     * @brief Handles now for this object.
     * @return The now value.
     */
    std::chrono::steady_clock::time_point Now() const noexcept;
    /**
     * @brief Handles supports windowing for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool SupportsWindowing() noexcept;
    /**
     * @brief Returns the current architecture.
     * @return The architecture value.
     */
    static BuildPlatformArchitecture GetArchitecture() noexcept;
    /**
     * @brief Returns the current operating system.
     * @return The operating system value.
     */
    static BuildPlatformOperatingSystem GetOperatingSystem() noexcept;
    /**
     * @brief Returns the current architecture name.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    static const char *GetArchitectureName() noexcept;
    /**
     * @brief Returns the current operating system name.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    static const char *GetOperatingSystemName() noexcept;
    /**
     * @brief Returns the current pointer width.
     * @return The pointer width value.
     */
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
