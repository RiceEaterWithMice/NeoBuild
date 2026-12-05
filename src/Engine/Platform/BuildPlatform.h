#pragma once

#include "../Core/BuildModule.h"
#include "../Core/BuildInputEvent.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

enum class BuildPlatformArchitecture : std::uint8_t
{
    Unknown,
    X86,
    X64,
    Arm32,
    Arm64
};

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

class BUILD_ENGINE_API BuildPlatform : public BuildModule
{
public:
    ~BuildPlatform() override;

    bool Initialize(const BuildEngineImports &imports) override;
    void Shutdown() noexcept override;

    bool CreateWindow(const BuildWindowOptions &options, std::string *error = nullptr);
    bool AttachExternalWindow(void *window, void *graphicsContext,
                              std::uint32_t width, std::uint32_t height) noexcept;
    void DestroyWindow() noexcept;
    static bool TranslateNativeEvent(const void *nativeEvent, BuildInputEvent &event) noexcept;
    bool PollEvents(std::vector<BuildInputEvent> &events);
    bool Present();
    bool MakeGraphicsContextCurrent();
    bool SetMouseCapture(bool captured);

    bool HasWindow() const noexcept;
    bool IsHeadless() const noexcept;
    bool IsRunning() const noexcept;
    void RequestQuit() noexcept;
    void *GetNativeWindow() const noexcept;
    void *GetGraphicsContext() const noexcept;
    std::uint32_t GetWindowWidth() const noexcept;
    std::uint32_t GetWindowHeight() const noexcept;

    void SetGameContentDirectory(const std::filesystem::path &path);
    std::filesystem::path GetGameContentDirectory() const;
    std::filesystem::path GetBasePath() const;
    std::filesystem::path ResolvePath(const std::filesystem::path &path) const;
    std::chrono::steady_clock::time_point Now() const noexcept;
    static bool SupportsWindowing() noexcept;
    static BuildPlatformArchitecture GetArchitecture() noexcept;
    static BuildPlatformOperatingSystem GetOperatingSystem() noexcept;
    static const char *GetArchitectureName() noexcept;
    static const char *GetOperatingSystemName() noexcept;
    static std::uint32_t GetPointerWidth() noexcept;
    static std::string GetEnvironmentVariable(const char *name);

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
    bool ownsWindow_ = false;
    bool ownsGraphicsContext_ = false;
    bool ownsTextInput_ = false;
#if defined(BUILD_ENGINE_HAS_SDL2)
    bool ownsSdl_ = false;
#endif
};
