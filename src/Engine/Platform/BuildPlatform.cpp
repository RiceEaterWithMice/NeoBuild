#include "BuildPlatform.h"

#include <cstdlib>

#if defined(BUILD_ENGINE_HAS_SDL2)
    #define SDL_MAIN_HANDLED
    #include <SDL.h>
#endif

#if defined(BUILD_ENGINE_HAS_SDL2)
static BuildKey TranslateSDLKey(SDL_Scancode scanCode) noexcept
{
    switch (scanCode)
    {
    case SDL_SCANCODE_A: return BuildKey::A;
    case SDL_SCANCODE_B: return BuildKey::B;
    case SDL_SCANCODE_C: return BuildKey::C;
    case SDL_SCANCODE_D: return BuildKey::D;
    case SDL_SCANCODE_E: return BuildKey::E;
    case SDL_SCANCODE_F: return BuildKey::F;
    case SDL_SCANCODE_G: return BuildKey::G;
    case SDL_SCANCODE_H: return BuildKey::H;
    case SDL_SCANCODE_I: return BuildKey::I;
    case SDL_SCANCODE_J: return BuildKey::J;
    case SDL_SCANCODE_K: return BuildKey::K;
    case SDL_SCANCODE_L: return BuildKey::L;
    case SDL_SCANCODE_M: return BuildKey::M;
    case SDL_SCANCODE_N: return BuildKey::N;
    case SDL_SCANCODE_O: return BuildKey::O;
    case SDL_SCANCODE_P: return BuildKey::P;
    case SDL_SCANCODE_Q: return BuildKey::Q;
    case SDL_SCANCODE_R: return BuildKey::R;
    case SDL_SCANCODE_S: return BuildKey::S;
    case SDL_SCANCODE_T: return BuildKey::T;
    case SDL_SCANCODE_U: return BuildKey::U;
    case SDL_SCANCODE_V: return BuildKey::V;
    case SDL_SCANCODE_W: return BuildKey::W;
    case SDL_SCANCODE_X: return BuildKey::X;
    case SDL_SCANCODE_Y: return BuildKey::Y;
    case SDL_SCANCODE_Z: return BuildKey::Z;
    case SDL_SCANCODE_0: return BuildKey::Digit0;
    case SDL_SCANCODE_1: return BuildKey::Digit1;
    case SDL_SCANCODE_2: return BuildKey::Digit2;
    case SDL_SCANCODE_3: return BuildKey::Digit3;
    case SDL_SCANCODE_4: return BuildKey::Digit4;
    case SDL_SCANCODE_5: return BuildKey::Digit5;
    case SDL_SCANCODE_6: return BuildKey::Digit6;
    case SDL_SCANCODE_7: return BuildKey::Digit7;
    case SDL_SCANCODE_8: return BuildKey::Digit8;
    case SDL_SCANCODE_9: return BuildKey::Digit9;
    case SDL_SCANCODE_UP: return BuildKey::Up;
    case SDL_SCANCODE_DOWN: return BuildKey::Down;
    case SDL_SCANCODE_LEFT: return BuildKey::Left;
    case SDL_SCANCODE_RIGHT: return BuildKey::Right;
    case SDL_SCANCODE_LSHIFT: return BuildKey::LeftShift;
    case SDL_SCANCODE_RSHIFT: return BuildKey::RightShift;
    case SDL_SCANCODE_LCTRL: return BuildKey::LeftControl;
    case SDL_SCANCODE_RCTRL: return BuildKey::RightControl;
    case SDL_SCANCODE_LALT: return BuildKey::LeftAlt;
    case SDL_SCANCODE_RALT: return BuildKey::RightAlt;
    case SDL_SCANCODE_SPACE: return BuildKey::Space;
    case SDL_SCANCODE_TAB: return BuildKey::Tab;
    case SDL_SCANCODE_RETURN: return BuildKey::Enter;
    case SDL_SCANCODE_KP_ENTER: return BuildKey::KeypadEnter;
    case SDL_SCANCODE_ESCAPE: return BuildKey::Escape;
    case SDL_SCANCODE_PAGEUP: return BuildKey::PageUp;
    case SDL_SCANCODE_PAGEDOWN: return BuildKey::PageDown;
    case SDL_SCANCODE_HOME: return BuildKey::Home;
    case SDL_SCANCODE_END: return BuildKey::End;
    case SDL_SCANCODE_INSERT: return BuildKey::Insert;
    case SDL_SCANCODE_DELETE: return BuildKey::Delete;
    case SDL_SCANCODE_BACKSPACE: return BuildKey::Backspace;
    case SDL_SCANCODE_COMMA: return BuildKey::Comma;
    case SDL_SCANCODE_PERIOD: return BuildKey::Period;
    case SDL_SCANCODE_MINUS: return BuildKey::Minus;
    case SDL_SCANCODE_EQUALS: return BuildKey::Equals;
    case SDL_SCANCODE_GRAVE: return BuildKey::Grave;
    case SDL_SCANCODE_F1: return BuildKey::F1;
    case SDL_SCANCODE_F2: return BuildKey::F2;
    case SDL_SCANCODE_F3: return BuildKey::F3;
    case SDL_SCANCODE_F4: return BuildKey::F4;
    case SDL_SCANCODE_F5: return BuildKey::F5;
    case SDL_SCANCODE_F6: return BuildKey::F6;
    case SDL_SCANCODE_F7: return BuildKey::F7;
    case SDL_SCANCODE_F8: return BuildKey::F8;
    case SDL_SCANCODE_F9: return BuildKey::F9;
    case SDL_SCANCODE_F10: return BuildKey::F10;
    case SDL_SCANCODE_F11: return BuildKey::F11;
    case SDL_SCANCODE_F12: return BuildKey::F12;
    default: return BuildKey::Unknown;
    }
}
#endif

BuildPlatformArchitecture BuildPlatform::GetArchitecture() noexcept
{
#if defined(_M_ARM64) || defined(_M_ARM64EC) || defined(__aarch64__) || defined(__arm64__)
    return BuildPlatformArchitecture::Arm64;
#elif defined(_M_ARM) || defined(__arm__)
    return BuildPlatformArchitecture::Arm32;
#elif defined(_M_X64) || defined(_M_AMD64) || defined(__x86_64__)
    return BuildPlatformArchitecture::X64;
#elif defined(_M_IX86) || defined(__i386__)
    return BuildPlatformArchitecture::X86;
#else
    return BuildPlatformArchitecture::Unknown;
#endif
}

BuildPlatformOperatingSystem BuildPlatform::GetOperatingSystem() noexcept
{
#if defined(_WIN32)
    return BuildPlatformOperatingSystem::Windows;
#elif defined(__APPLE__) && defined(__MACH__)
    return BuildPlatformOperatingSystem::MacOS;
#elif defined(__FreeBSD__)
    return BuildPlatformOperatingSystem::FreeBSD;
#elif defined(__OpenBSD__)
    return BuildPlatformOperatingSystem::OpenBSD;
#elif defined(__NetBSD__)
    return BuildPlatformOperatingSystem::NetBSD;
#elif defined(__DragonFly__)
    return BuildPlatformOperatingSystem::DragonFlyBSD;
#elif defined(__ANDROID__) || defined(__linux__)
    return BuildPlatformOperatingSystem::Linux;
#elif defined(__unix__)
    return BuildPlatformOperatingSystem::Unix;
#else
    return BuildPlatformOperatingSystem::Unknown;
#endif
}

const char *BuildPlatform::GetArchitectureName() noexcept
{
    switch (GetArchitecture())
    {
    case BuildPlatformArchitecture::X86: return "x86";
    case BuildPlatformArchitecture::X64: return "x86_64";
    case BuildPlatformArchitecture::Arm32: return "ARM32";
    case BuildPlatformArchitecture::Arm64: return "ARM64";
    default: return "unknown";
    }
}

const char *BuildPlatform::GetOperatingSystemName() noexcept
{
    switch (GetOperatingSystem())
    {
    case BuildPlatformOperatingSystem::Windows: return "Windows";
    case BuildPlatformOperatingSystem::MacOS: return "macOS";
    case BuildPlatformOperatingSystem::Linux: return "Linux";
    case BuildPlatformOperatingSystem::FreeBSD: return "FreeBSD";
    case BuildPlatformOperatingSystem::OpenBSD: return "OpenBSD";
    case BuildPlatformOperatingSystem::NetBSD: return "NetBSD";
    case BuildPlatformOperatingSystem::DragonFlyBSD: return "DragonFly BSD";
    case BuildPlatformOperatingSystem::Unix: return "Unix";
    default: return "unknown";
    }
}

std::uint32_t BuildPlatform::GetPointerWidth() noexcept
{
    return static_cast<std::uint32_t>(sizeof(void *) * 8u);
}

std::string BuildPlatform::GetEnvironmentVariable(const char *name)
{
    if (!name || !*name) return {};

#if defined(_MSC_VER)
    char *value = nullptr;
    std::size_t valueSize = 0;
    if (_dupenv_s(&value, &valueSize, name) != 0 || !value)
    {
        std::free(value);
        return {};
    }

    const std::size_t valueLength = valueSize > 0 ? valueSize - 1 : 0;
    std::string result(value, valueLength);
    std::free(value);
    return result;
#else
    const char *value = std::getenv(name);
    return value ? value : std::string{};
#endif
}

BuildPlatform::~BuildPlatform()
{
    DestroyWindow();
}

bool BuildPlatform::Initialize(const BuildEngineImports &imports)
{
    if (!BuildModule::Initialize(imports)) return false;

    std::error_code error;
    basePath_ = std::filesystem::current_path(error);
    if (error) basePath_.clear();
    return true;
}

void BuildPlatform::Shutdown() noexcept
{
    DestroyWindow();
    basePath_.clear();
    gameContentDirectory_.clear();
    BuildModule::Shutdown();
}

bool BuildPlatform::CreateWindow(const BuildWindowOptions &options, std::string *error)
{
    if (HasWindow())
    {
        if (error) *error = "A window is already created";
        return false;
    }
    if (options.width == 0 || options.height == 0)
    {
        if (error) *error = "Window dimensions must be non-zero";
        return false;
    }

    windowWidth_ = options.width;
    windowHeight_ = options.height;
    headless_ = options.headless;
    running_ = true;

    if (headless_) return true;

#if defined(BUILD_ENGINE_HAS_SDL2)
    if ((SDL_WasInit(SDL_INIT_VIDEO) & SDL_INIT_VIDEO) == 0)
    {
        if (SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0)
        {
            if (error) *error = SDL_GetError();
            running_ = false;
            return false;
        }
        ownsSdl_ = true;
    }

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    // The renderer needs an OpenGL 3.3 core profile. macOS only provides core
    // contexts that are forward compatible.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
#if defined(__APPLE__)
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif

    std::uint32_t flags = SDL_WINDOW_OPENGL;
    if (options.resizable) flags |= SDL_WINDOW_RESIZABLE;
    if (options.highDpi) flags |= SDL_WINDOW_ALLOW_HIGHDPI;

    SDL_Window *window = SDL_CreateWindow(
        options.title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        static_cast<int>(options.width), static_cast<int>(options.height), flags);
    if (!window)
    {
        if (error) *error = SDL_GetError();
        DestroyWindow();
        return false;
    }

    SDL_GLContext context = SDL_GL_CreateContext(window);
    if (!context)
    {
        if (error) *error = SDL_GetError();
        SDL_DestroyWindow(window);
        DestroyWindow();
        return false;
    }

    window_ = window;
    graphicsContext_ = context;
    ownsWindow_ = true;
    ownsGraphicsContext_ = true;
    ownsTextInput_ = true;
    if (SDL_GL_MakeCurrent(window, context) != 0)
    {
        if (error) *error = SDL_GetError();
        DestroyWindow();
        return false;
    }
    SDL_GL_SetSwapInterval(options.verticalSync ? 1 : 0);
    SDL_StartTextInput();
    hasFocus_ = true;

    int drawableWidth = 0;
    int drawableHeight = 0;
    SDL_GL_GetDrawableSize(window, &drawableWidth, &drawableHeight);
    windowWidth_ = static_cast<std::uint32_t>(drawableWidth > 0 ? drawableWidth : static_cast<int>(options.width));
    windowHeight_ = static_cast<std::uint32_t>(drawableHeight > 0 ? drawableHeight : static_cast<int>(options.height));
    return true;
#else
    if (error) *error = "This BuildEngine build has no SDL2 window backend; use --headless or rebuild with SDL2";
    running_ = false;
    return false;
#endif
}

bool BuildPlatform::AttachExternalWindow(void *window, void *graphicsContext,
                                         std::uint32_t width, std::uint32_t height) noexcept
{
    if (!window || !graphicsContext || width == 0 || height == 0 ||
        window_ || graphicsContext_)
        return false;

    window_ = window;
    graphicsContext_ = graphicsContext;
    windowWidth_ = width;
    windowHeight_ = height;
    headless_ = false;
    running_ = true;
    hasFocus_ = true;
    mouseCaptured_ = false;
    ownsWindow_ = false;
    ownsGraphicsContext_ = false;
    ownsTextInput_ = false;
    return true;
}

void BuildPlatform::DestroyWindow() noexcept
{
#if defined(BUILD_ENGINE_HAS_SDL2)
    if (mouseCaptured_ && window_) SetMouseCapture(false);
    mouseCaptured_ = false;
    if (ownsTextInput_) SDL_StopTextInput();
    if (graphicsContext_ && ownsGraphicsContext_)
        SDL_GL_DeleteContext(static_cast<SDL_GLContext>(graphicsContext_));
    if (window_ && ownsWindow_)
        SDL_DestroyWindow(static_cast<SDL_Window *>(window_));
    graphicsContext_ = nullptr;
    window_ = nullptr;
    ownsWindow_ = false;
    ownsGraphicsContext_ = false;
    ownsTextInput_ = false;
    if (ownsSdl_)
    {
        SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER);
        ownsSdl_ = false;
    }
#else
    window_ = nullptr;
    graphicsContext_ = nullptr;
    ownsWindow_ = false;
    ownsGraphicsContext_ = false;
    ownsTextInput_ = false;
#endif
    running_ = false;
    headless_ = true;
    hasFocus_ = false;
    windowWidth_ = 0;
    windowHeight_ = 0;
}

bool BuildPlatform::TranslateNativeEvent(const void *nativeEvent,
                                          BuildInputEvent &event) noexcept
{
#if defined(BUILD_ENGINE_HAS_SDL2)
    if (!nativeEvent) return false;
    const SDL_Event &source = *static_cast<const SDL_Event *>(nativeEvent);
    event = {};
    event.timestamp = source.common.timestamp;

    switch (source.type)
    {
    case SDL_QUIT:
        event.type = BuildInputEventType::Quit;
        break;
    case SDL_WINDOWEVENT:
        if (source.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
            event.type = BuildInputEventType::FocusLost;
        else if (source.window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
            event.type = BuildInputEventType::FocusGained;
        else if (source.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                 source.window.event == SDL_WINDOWEVENT_RESIZED)
        {
            event.type = BuildInputEventType::WindowResized;
            event.width = source.window.data1;
            event.height = source.window.data2;
        }
        break;
    case SDL_KEYDOWN:
    case SDL_KEYUP:
        event.type = source.type == SDL_KEYDOWN
            ? BuildInputEventType::KeyDown : BuildInputEventType::KeyUp;
        event.keyCode = source.key.keysym.sym;
        event.key = TranslateSDLKey(source.key.keysym.scancode);
        event.scanCode = static_cast<std::int32_t>(source.key.keysym.scancode);
        event.repeat = source.key.repeat != 0;
        break;
    case SDL_TEXTINPUT:
        event.type = BuildInputEventType::TextInput;
        for (std::size_t index = 0; index + 1 < sizeof(event.text) &&
             source.text.text[index] != '\0'; ++index)
            event.text[index] = source.text.text[index];
        break;
    case SDL_MOUSEMOTION:
        event.type = BuildInputEventType::MouseMoved;
        event.mouseX = source.motion.x;
        event.mouseY = source.motion.y;
        event.deltaX = source.motion.xrel;
        event.deltaY = source.motion.yrel;
        break;
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
        event.type = source.type == SDL_MOUSEBUTTONDOWN
            ? BuildInputEventType::MouseButtonDown : BuildInputEventType::MouseButtonUp;
        event.mouseButton = source.button.button;
        event.mouseX = source.button.x;
        event.mouseY = source.button.y;
        break;
    case SDL_MOUSEWHEEL:
        event.type = BuildInputEventType::MouseWheel;
        event.wheelX = source.wheel.x;
        event.wheelY = source.wheel.y;
        break;
    default:
        break;
    }
    return event.type != BuildInputEventType::None;
#else
    (void)nativeEvent;
    (void)event;
    return false;
#endif
}

bool BuildPlatform::PollEvents(std::vector<BuildInputEvent> &events)
{
    events.clear();
#if defined(BUILD_ENGINE_HAS_SDL2)
    if (!headless_)
    {
        SDL_Event nativeEvent;
        while (SDL_PollEvent(&nativeEvent))
        {
            BuildInputEvent event;
            event.timestamp = nativeEvent.common.timestamp;
            switch (nativeEvent.type)
            {
            case SDL_QUIT:
                event.type = BuildInputEventType::Quit;
                running_ = false;
                break;
            case SDL_WINDOWEVENT:
                if (nativeEvent.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
                {
                    hasFocus_ = false;
                    if (mouseCaptured_)
                    {
                        SDL_SetRelativeMouseMode(SDL_FALSE);
                        SDL_SetWindowGrab(static_cast<SDL_Window *>(window_), SDL_FALSE);
                        SDL_ShowCursor(SDL_ENABLE);
                        mouseCaptured_ = false;
                    }
                    event.type = BuildInputEventType::FocusLost;
                } else if (nativeEvent.window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
                {
                    hasFocus_ = true;
                    event.type = BuildInputEventType::FocusGained;
                } else if (nativeEvent.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                    nativeEvent.window.event == SDL_WINDOWEVENT_RESIZED)
                {
                    event.type = BuildInputEventType::WindowResized;
                    int drawableWidth = nativeEvent.window.data1;
                    int drawableHeight = nativeEvent.window.data2;
                    if (window_)
                        SDL_GL_GetDrawableSize(static_cast<SDL_Window *>(window_),
                                               &drawableWidth, &drawableHeight);
                    event.width = drawableWidth;
                    event.height = drawableHeight;
                    if (event.width > 0 && event.height > 0)
                    {
                        windowWidth_ = static_cast<std::uint32_t>(event.width);
                        windowHeight_ = static_cast<std::uint32_t>(event.height);
                    }
                }
                break;
            case SDL_KEYDOWN:
            case SDL_KEYUP:
                event.type = nativeEvent.type == SDL_KEYDOWN
                    ? BuildInputEventType::KeyDown : BuildInputEventType::KeyUp;
                event.keyCode = nativeEvent.key.keysym.sym;
                event.key = TranslateSDLKey(nativeEvent.key.keysym.scancode);
                event.scanCode = static_cast<std::int32_t>(nativeEvent.key.keysym.scancode);
                event.repeat = nativeEvent.key.repeat != 0;
                break;
            case SDL_TEXTINPUT:
                event.type = BuildInputEventType::TextInput;
                for (std::size_t index = 0; index + 1 < sizeof(event.text) &&
                     nativeEvent.text.text[index] != '\0'; ++index)
                    event.text[index] = nativeEvent.text.text[index];
                break;
            case SDL_MOUSEMOTION:
                event.type = BuildInputEventType::MouseMoved;
                event.mouseX = nativeEvent.motion.x;
                event.mouseY = nativeEvent.motion.y;
                event.deltaX = nativeEvent.motion.xrel;
                event.deltaY = nativeEvent.motion.yrel;
                break;
            case SDL_MOUSEBUTTONDOWN:
            case SDL_MOUSEBUTTONUP:
                event.type = nativeEvent.type == SDL_MOUSEBUTTONDOWN
                    ? BuildInputEventType::MouseButtonDown : BuildInputEventType::MouseButtonUp;
                event.mouseButton = nativeEvent.button.button;
                event.mouseX = nativeEvent.button.x;
                event.mouseY = nativeEvent.button.y;
                break;
            case SDL_MOUSEWHEEL:
                event.type = BuildInputEventType::MouseWheel;
                event.wheelX = nativeEvent.wheel.x;
                event.wheelY = nativeEvent.wheel.y;
                break;
            default:
                break;
            }
            if (event.type != BuildInputEventType::None) events.push_back(event);
        }
    }
#endif
    return running_;
}

bool BuildPlatform::Present()
{
#if defined(BUILD_ENGINE_HAS_SDL2)
    if (window_) SDL_GL_SwapWindow(static_cast<SDL_Window *>(window_));
#endif
    return running_;
}

bool BuildPlatform::MakeGraphicsContextCurrent()
{
#if defined(BUILD_ENGINE_HAS_SDL2)
    if (!window_ || !graphicsContext_) return headless_;
    return SDL_GL_MakeCurrent(static_cast<SDL_Window *>(window_),
                              static_cast<SDL_GLContext>(graphicsContext_)) == 0;
#else
    return headless_;
#endif
}

bool BuildPlatform::SetMouseCapture(bool captured)
{
#if defined(BUILD_ENGINE_HAS_SDL2)
    if (!window_) return false;
    if (captured && !hasFocus_) return false;
    if (mouseCaptured_ == captured) return true;

    SDL_Window *window = static_cast<SDL_Window *>(window_);
    if (SDL_SetRelativeMouseMode(captured ? SDL_TRUE : SDL_FALSE) != 0)
        return false;

    SDL_SetWindowGrab(window, captured ? SDL_TRUE : SDL_FALSE);
    SDL_ShowCursor(captured ? SDL_DISABLE : SDL_ENABLE);
    mouseCaptured_ = captured;
    return true;
#else
    (void)captured;
    return false;
#endif
}

bool BuildPlatform::HasWindow() const noexcept { return window_ != nullptr; }
bool BuildPlatform::IsHeadless() const noexcept { return headless_; }
bool BuildPlatform::IsRunning() const noexcept { return running_; }
void BuildPlatform::RequestQuit() noexcept { running_ = false; }
void *BuildPlatform::GetNativeWindow() const noexcept { return window_; }
void *BuildPlatform::GetGraphicsContext() const noexcept { return graphicsContext_; }
std::uint32_t BuildPlatform::GetWindowWidth() const noexcept { return windowWidth_; }
std::uint32_t BuildPlatform::GetWindowHeight() const noexcept { return windowHeight_; }

void BuildPlatform::SetGameContentDirectory(const std::filesystem::path &path)
{
    gameContentDirectory_ = path.empty() ? std::filesystem::path{} : std::filesystem::absolute(path).lexically_normal();
}

std::filesystem::path BuildPlatform::GetGameContentDirectory() const { return gameContentDirectory_; }
std::filesystem::path BuildPlatform::GetBasePath() const { return basePath_; }

std::filesystem::path BuildPlatform::ResolvePath(const std::filesystem::path &path) const
{
    if (path.is_absolute()) return path;
    if (!gameContentDirectory_.empty()) return gameContentDirectory_ / path;
    if (basePath_.empty()) return path;
    return basePath_ / path;
}

std::chrono::steady_clock::time_point BuildPlatform::Now() const noexcept
{
    return std::chrono::steady_clock::now();
}

bool BuildPlatform::SupportsWindowing() noexcept
{
#if defined(BUILD_ENGINE_HAS_SDL2)
    return true;
#else
    return false;
#endif
}
