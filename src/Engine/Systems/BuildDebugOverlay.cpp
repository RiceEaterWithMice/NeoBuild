#include "BuildDebugOverlay.h"

#include "BuildConsole.h"
#include "../Core/BuildEngineAPI.h"
#include "../Core/BuildWorld.h"
#include "../Platform/BuildPlatform.h"
#include "../Platform/BuildPath.h"
#include "../Resources/BuildFileSystem.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <limits>
#include <string_view>
#include <vector>

#if defined(BUILD_ENGINE_HAS_IMGUI)
    #include "BuildImGuiStyle.h"
    #include <imgui.h>
    #include <backends/imgui_impl_opengl3.h>
    #include <imslug.h>
    #include <imslug_impl_opengl3.h>
    #if defined(BUILD_ENGINE_HAS_SDL2)
        #include <SDL.h>
    #endif
#endif

#if defined(BUILD_ENGINE_HAS_IMGUI)
class BuildImGuiContextScope final
{
public:
    explicit BuildImGuiContextScope(ImGuiContext *context) noexcept
        : previousContext_(ImGui::GetCurrentContext())
    {
        if (context) ImGui::SetCurrentContext(context);
    }

    ~BuildImGuiContextScope()
    {
        ImGui::SetCurrentContext(previousContext_);
    }

private:
    ImGuiContext *previousContext_ = nullptr;
};

#if defined(__APPLE__)
static constexpr const char *BuildImGuiGlslVersion = "#version 150";
#else
static constexpr const char *BuildImGuiGlslVersion = "#version 330 core";
#endif

static ImFont *BuildLoadRobotoFont(const BuildEngineImports &imports)
{
    if (!imports.fileSystem) return nullptr;

    std::filesystem::path fontPath;
#if defined(BUILD_ENGINE_HAS_SDL2)
    if (char *basePath = SDL_GetBasePath())
    {
        fontPath = BuildPathFromUtf8(basePath) / "Fonts" / "Roboto-Medium.ttf";
        SDL_free(basePath);
    }
#endif
    if (fontPath.empty() && imports.platform)
        fontPath = imports.platform->ResolvePath("Fonts/Roboto-Medium.ttf");
    if (fontPath.empty()) return nullptr;

    std::vector<std::uint8_t> fontData;
    if (!imports.fileSystem->ReadFile(fontPath, fontData) || fontData.empty() ||
        fontData.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        return nullptr;

    void *ownedFontData = ImGui::MemAlloc(fontData.size());
    if (!ownedFontData) return nullptr;
    std::memcpy(ownedFontData, fontData.data(), fontData.size());

    // The font atlas owns this buffer and releases it with the ImGui context.
    return ImSlug::AddFontFromMemoryTTF(
        ownedFontData, static_cast<int>(fontData.size()), 16.0f);
}

static ImGuiKey BuildImGuiKey(BuildKey key) noexcept
{
    switch (key)
    {
    case BuildKey::A: return ImGuiKey_A;
    case BuildKey::B: return ImGuiKey_B;
    case BuildKey::C: return ImGuiKey_C;
    case BuildKey::D: return ImGuiKey_D;
    case BuildKey::E: return ImGuiKey_E;
    case BuildKey::F: return ImGuiKey_F;
    case BuildKey::G: return ImGuiKey_G;
    case BuildKey::H: return ImGuiKey_H;
    case BuildKey::I: return ImGuiKey_I;
    case BuildKey::J: return ImGuiKey_J;
    case BuildKey::K: return ImGuiKey_K;
    case BuildKey::L: return ImGuiKey_L;
    case BuildKey::M: return ImGuiKey_M;
    case BuildKey::N: return ImGuiKey_N;
    case BuildKey::O: return ImGuiKey_O;
    case BuildKey::P: return ImGuiKey_P;
    case BuildKey::Q: return ImGuiKey_Q;
    case BuildKey::R: return ImGuiKey_R;
    case BuildKey::S: return ImGuiKey_S;
    case BuildKey::T: return ImGuiKey_T;
    case BuildKey::U: return ImGuiKey_U;
    case BuildKey::V: return ImGuiKey_V;
    case BuildKey::W: return ImGuiKey_W;
    case BuildKey::X: return ImGuiKey_X;
    case BuildKey::Y: return ImGuiKey_Y;
    case BuildKey::Z: return ImGuiKey_Z;
    case BuildKey::Digit0: return ImGuiKey_0;
    case BuildKey::Digit1: return ImGuiKey_1;
    case BuildKey::Digit2: return ImGuiKey_2;
    case BuildKey::Digit3: return ImGuiKey_3;
    case BuildKey::Digit4: return ImGuiKey_4;
    case BuildKey::Digit5: return ImGuiKey_5;
    case BuildKey::Digit6: return ImGuiKey_6;
    case BuildKey::Digit7: return ImGuiKey_7;
    case BuildKey::Digit8: return ImGuiKey_8;
    case BuildKey::Digit9: return ImGuiKey_9;
    case BuildKey::Up: return ImGuiKey_UpArrow;
    case BuildKey::Down: return ImGuiKey_DownArrow;
    case BuildKey::Left: return ImGuiKey_LeftArrow;
    case BuildKey::Right: return ImGuiKey_RightArrow;
    case BuildKey::LeftShift: return ImGuiKey_LeftShift;
    case BuildKey::RightShift: return ImGuiKey_RightShift;
    case BuildKey::LeftControl: return ImGuiKey_LeftCtrl;
    case BuildKey::RightControl: return ImGuiKey_RightCtrl;
    case BuildKey::LeftAlt: return ImGuiKey_LeftAlt;
    case BuildKey::RightAlt: return ImGuiKey_RightAlt;
    case BuildKey::Space: return ImGuiKey_Space;
    case BuildKey::Tab: return ImGuiKey_Tab;
    case BuildKey::Enter: return ImGuiKey_Enter;
    case BuildKey::KeypadEnter: return ImGuiKey_KeypadEnter;
    case BuildKey::Escape: return ImGuiKey_Escape;
    case BuildKey::PageUp: return ImGuiKey_PageUp;
    case BuildKey::PageDown: return ImGuiKey_PageDown;
    case BuildKey::Home: return ImGuiKey_Home;
    case BuildKey::End: return ImGuiKey_End;
    case BuildKey::Insert: return ImGuiKey_Insert;
    case BuildKey::Delete: return ImGuiKey_Delete;
    case BuildKey::Backspace: return ImGuiKey_Backspace;
    case BuildKey::Comma: return ImGuiKey_Comma;
    case BuildKey::Period: return ImGuiKey_Period;
    case BuildKey::Minus: return ImGuiKey_Minus;
    case BuildKey::Equals: return ImGuiKey_Equal;
    case BuildKey::Grave: return ImGuiKey_GraveAccent;
    case BuildKey::F1: return ImGuiKey_F1;
    case BuildKey::F2: return ImGuiKey_F2;
    case BuildKey::F3: return ImGuiKey_F3;
    case BuildKey::F4: return ImGuiKey_F4;
    case BuildKey::F5: return ImGuiKey_F5;
    case BuildKey::F6: return ImGuiKey_F6;
    case BuildKey::F7: return ImGuiKey_F7;
    case BuildKey::F8: return ImGuiKey_F8;
    case BuildKey::F9: return ImGuiKey_F9;
    case BuildKey::F10: return ImGuiKey_F10;
    case BuildKey::F11: return ImGuiKey_F11;
    case BuildKey::F12: return ImGuiKey_F12;
    default: return ImGuiKey_None;
    }
}
#endif

bool BuildDebugOverlay::Initialize(const BuildEngineImports &imports)
{
    if (!BuildModule::Initialize(imports)) return false;

#if defined(BUILD_ENGINE_HAS_IMGUI)
    if (imports.platform && imports.platform->HasWindow() && imports.renderer &&
        imports.platform->MakeGraphicsContextCurrent())
    {
        IMGUI_CHECKVERSION();
        ImGuiContext *previousContext = ImGui::GetCurrentContext();
        ownsImGuiContext_ = hostContext_ == nullptr && previousContext == nullptr;
        imguiContext_ = hostContext_ ? hostContext_ :
            (ownsImGuiContext_ ? ImGui::CreateContext() : previousContext);
        sharedHostContext_ = !ownsImGuiContext_;
        ImGui::SetCurrentContext(imguiContext_);

        if (!imguiContext_)
        {
            ImGui::SetCurrentContext(previousContext);
            BuildModule::Shutdown();
            return false;
        }

        ImGuiIO &io = ImGui::GetIO();
        if (ownsImGuiContext_)
        {
            io.IniFilename = nullptr;
            io.LogFilename = nullptr;
            io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
            io.BackendPlatformName = "BuildEngine";
            BuildSetDarkPastelImGuiStyle();
        }

        if (io.BackendRendererUserData)
        {
            available_ = io.BackendRendererName &&
                std::strcmp(io.BackendRendererName, "imgui_impl_opengl3") == 0 &&
                ImSlug::IsRegistered(io.FontDefault);
            if (!available_ && imports.console)
                imports.console->AddLog("Error: the shared ImGui context is not using the BuildEngine imslug renderer");
        } else
        {
            const bool rendererReady = ImGui_ImplOpenGL3_Init(BuildImGuiGlslVersion);
            const bool slugReady = rendererReady && ImSlug::Init();
            const bool slugRendererReady = slugReady &&
                ImSlug::ImSlug_ImplOpenGL3_Init(BuildImGuiGlslVersion);
            ImFont *roboto = slugRendererReady ? BuildLoadRobotoFont(imports) : nullptr;

            if (!rendererReady || !slugReady || !slugRendererReady || !roboto)
            {
                if (slugRendererReady) ImSlug::ImSlug_ImplOpenGL3_Shutdown();
                if (slugReady) ImSlug::Shutdown();
                if (rendererReady) ImGui_ImplOpenGL3_Shutdown();
                if (ownsImGuiContext_) ImGui::DestroyContext(imguiContext_);
                imguiContext_ = nullptr;
                ownsImGuiContext_ = false;
                sharedHostContext_ = false;
                ImGui::SetCurrentContext(previousContext);
                if (imports.console)
                    imports.console->AddLog("Error: could not initialize imslug with Fonts/Roboto-Medium.ttf");
                BuildModule::Shutdown();
                return false;
            }

            io.FontDefault = roboto;
            ownsRenderer_ = true;
            available_ = true;
            if (imports.console)
                imports.console->AddLog("imslug developer overlay initialized with Roboto");
        }

        ImGui::SetCurrentContext(previousContext);
        if (!available_)
        {
            if (ownsImGuiContext_) ImGui::DestroyContext(imguiContext_);
            imguiContext_ = nullptr;
            ownsImGuiContext_ = false;
            sharedHostContext_ = false;
            BuildModule::Shutdown();
            return false;
        }
    }
#endif
    return true;
}

void BuildDebugOverlay::Shutdown() noexcept
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    if (imguiContext_)
    {
        ImGuiContext *context = imguiContext_;
        ImGuiContext *previousContext = ImGui::GetCurrentContext();
        ImGui::SetCurrentContext(context);
        if (ownsRenderer_)
        {
            ImSlug::ImSlug_ImplOpenGL3_Shutdown();
            ImSlug::Shutdown();
            ImGui_ImplOpenGL3_Shutdown();
        }
        if (ownsImGuiContext_)
        {
            if (previousContext == context) previousContext = nullptr;
            ImGui::DestroyContext(context);
        }
        imguiContext_ = nullptr;
        ownsImGuiContext_ = false;
        ownsRenderer_ = false;
        sharedHostContext_ = false;
        hostContext_ = nullptr;
        ImGui::SetCurrentContext(previousContext);
    }
    hostContext_ = nullptr;
#endif
    available_ = false;
    consoleOpen_ = false;
    consoleSlide_ = 0.0f;
    logCache_.clear();
    logCacheValid_ = false;
    fpsHistory_.fill(0.0f);
    fpsHistoryIndex_ = 0;
    fpsHistoryCount_ = 0;
    commandBuffer_.fill('\0');
    commandHistory_.clear();
    commandHistoryIndex_ = 0;
    BuildModule::Shutdown();
}

bool BuildDebugOverlay::ProcessEvent(const BuildInputEvent &event)
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    if (!available_ || !imguiContext_) return false;

    BuildImGuiContextScope contextScope(imguiContext_);
    if (sharedHostContext_)
    {
        if (!consoleEnabled_) return false;
        bool consumed = false;
        if (event.type == BuildInputEventType::KeyDown && !event.repeat)
        {
            const bool graveKey = event.key == BuildKey::Grave ||
                event.keyCode == 96 || event.keyCode == 126;
            if (graveKey)
            {
                ToggleConsole();
                focusCommandInput_ = consoleOpen_;
                consumed = true;
            } else if (consoleOpen_ && event.key == BuildKey::Escape)
            {
                SetConsoleOpen(false);
                consumed = true;
            }
        }
        if (consoleOpen_ && event.type != BuildInputEventType::FocusLost &&
            event.type != BuildInputEventType::FocusGained)
            consumed = true;
        return consumed;
    }

    ImGuiIO &io = ImGui::GetIO();
    bool consumed = false;
    switch (event.type)
    {
    case BuildInputEventType::KeyDown:
    case BuildInputEventType::KeyUp:
    {
        const bool pressed = event.type == BuildInputEventType::KeyDown;
        const ImGuiKey key = BuildImGuiKey(event.key);
        if (key != ImGuiKey_None) io.AddKeyEvent(key, pressed);

        if (event.key == BuildKey::LeftControl || event.key == BuildKey::RightControl)
            io.AddKeyEvent(ImGuiMod_Ctrl, pressed);
        else if (event.key == BuildKey::LeftShift || event.key == BuildKey::RightShift)
            io.AddKeyEvent(ImGuiMod_Shift, pressed);
        else if (event.key == BuildKey::LeftAlt || event.key == BuildKey::RightAlt)
            io.AddKeyEvent(ImGuiMod_Alt, pressed);

        // Some keyboard layouts report the key as text rather than the Grave enum.
        const bool graveKey = event.key == BuildKey::Grave ||
            event.keyCode == 96 || event.keyCode == 126;
        if (consoleEnabled_ && pressed && !event.repeat && graveKey)
        {
            ToggleConsole();
            focusCommandInput_ = consoleOpen_;
            consumed = true;
        }
        else if (pressed && consoleOpen_ && event.key == BuildKey::Escape)
        {
            SetConsoleOpen(false);
            consumed = true;
        }
        else if (consoleOpen_)
        {
            consumed = true;
        }
        break;
    }
    case BuildInputEventType::TextInput:
        // The key that opens the console also produces a text event; keep it out of the command line.
        if (event.text[0] != '`' && event.text[0] != '~')
            io.AddInputCharactersUTF8(event.text);
        consumed = consoleOpen_;
        break;
    case BuildInputEventType::MouseMoved:
        io.AddMousePosEvent(static_cast<float>(event.mouseX), static_cast<float>(event.mouseY));
        consumed = consoleOpen_;
        break;
    case BuildInputEventType::MouseButtonDown:
    case BuildInputEventType::MouseButtonUp:
    {
        const bool pressed = event.type == BuildInputEventType::MouseButtonDown;
        int button = -1;
        if (event.mouseButton == 1) button = 0;
        else if (event.mouseButton == 3) button = 1;
        else if (event.mouseButton == 2) button = 2;
        else if (event.mouseButton == 4) button = 3;
        else if (event.mouseButton == 5) button = 4;
        if (button >= 0) io.AddMouseButtonEvent(button, pressed);
        consumed = consoleOpen_;
        break;
    }
    case BuildInputEventType::MouseWheel:
        io.AddMouseWheelEvent(static_cast<float>(event.wheelX), static_cast<float>(event.wheelY));
        consumed = consoleOpen_;
        break;
    case BuildInputEventType::FocusLost:
        io.AddFocusEvent(false);
        consumed = consoleOpen_;
        break;
    case BuildInputEventType::FocusGained:
        io.AddFocusEvent(true);
        consumed = consoleOpen_;
        break;
    default:
        break;
    }
    return consumed;
#else
    (void)event;
    return false;
#endif
}

void BuildDebugOverlay::PrepareFrame(double deltaSeconds) noexcept
{
    if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0) return;
    frameDeltaSeconds_ = std::clamp(deltaSeconds, 0.0001, 1.0);
    currentFps_ = static_cast<float>(1.0 / frameDeltaSeconds_);
    fpsHistory_[fpsHistoryIndex_] = currentFps_;
    fpsHistoryIndex_ = (fpsHistoryIndex_ + 1) % fpsHistory_.size();
    fpsHistoryCount_ = std::min(fpsHistoryCount_ + 1, fpsHistory_.size());

    // The console drops down from the top edge like the classic Quake one.
    constexpr double SlideSeconds = 0.25;
    const float step = static_cast<float>(frameDeltaSeconds_ / SlideSeconds);
    consoleSlide_ = std::clamp(consoleSlide_ + (consoleOpen_ ? step : -step), 0.0f, 1.0f);
}

bool BuildDebugOverlay::RenderFrame()
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    if (!available_ || !imguiContext_ || !imports_ || !imports_->world) return true;
    if (imports_->platform && !imports_->platform->MakeGraphicsContextCurrent())
        return false;

    BuildImGuiContextScope contextScope(imguiContext_);
    if (!sharedHostContext_)
    {
        ImGuiIO &io = ImGui::GetIO();
        io.DisplaySize = ImVec2(static_cast<float>(imports_->world->viewport.width),
                                static_cast<float>(imports_->world->viewport.height));
        io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
        io.DeltaTime = static_cast<float>(frameDeltaSeconds_);
        ImGui_ImplOpenGL3_NewFrame();
        ImGui::NewFrame();
    }

    if (showPerformance_) DrawPerformanceWindow();
    if (consoleEnabled_ && (consoleOpen_ || consoleSlide_ > 0.0f)) DrawConsoleWindow();

    if (!sharedHostContext_)
    {
        ImGui::Render();
        if (!ImSlug::ImSlug_ImplOpenGL3_UploadPools()) return false;
        ImSlug::ImSlug_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }
#else
    (void)this;
#endif
    return true;
}

bool BuildDebugOverlay::BeginHostFrame()
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    if (!available_ || !sharedHostContext_ || !ownsRenderer_ || !imguiContext_)
        return false;
    if (imports_ && imports_->platform &&
        !imports_->platform->MakeGraphicsContextCurrent())
        return false;
    BuildImGuiContextScope contextScope(imguiContext_);
    ImGui_ImplOpenGL3_NewFrame();
    return true;
#else
    return false;
#endif
}

bool BuildDebugOverlay::RenderHostFrame()
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    if (!available_ || !sharedHostContext_ || !ownsRenderer_ || !imguiContext_)
        return false;
    if (imports_ && imports_->platform &&
        !imports_->platform->MakeGraphicsContextCurrent())
        return false;
    BuildImGuiContextScope contextScope(imguiContext_);
    ImGui::Render();
    if (!ImSlug::ImSlug_ImplOpenGL3_UploadPools()) return false;
    ImSlug::ImSlug_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    return true;
#else
    return false;
#endif
}

void BuildDebugOverlay::DrawPerformanceWindow()
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    float viewportLeft = 0.0f;
    float viewportTop = 0.0f;
    if (sharedHostContext_ && !ownsRenderer_ && imports_ && imports_->world)
    {
        const BuildViewport &viewport = imports_->world->viewport;
        viewportLeft = static_cast<float>(viewport.x);
        viewportTop = ImGui::GetIO().DisplaySize.y -
            static_cast<float>(viewport.y + viewport.height);
    }
    ImGui::SetNextWindowPos(ImVec2(viewportLeft + 12.0f, viewportTop + 12.0f), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.45f);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav |
        ImGuiWindowFlags_NoInputs;
    if (ImGui::Begin("Performance", nullptr, flags))
    {
        ImGui::Text("FPS: %.1f", static_cast<double>(currentFps_));
        ImGui::SameLine();
        ImGui::Text("Frame: %.2f ms", frameDeltaSeconds_ * 1000.0);
        if (fpsHistoryCount_ > 1)
        {
            ImGui::PlotLines("##FPSHistory", fpsHistory_.data(),
                             static_cast<int>(fpsHistoryCount_),
                             static_cast<int>(fpsHistoryCount_ == fpsHistory_.size() ? fpsHistoryIndex_ : 0), nullptr,
                             0.0f, std::max(120.0f, currentFps_ * 1.25f),
                             ImVec2(250.0f, 55.0f));
        }
    }
    ImGui::End();
#endif
}

#if defined(BUILD_ENGINE_HAS_IMGUI)
// Quake-style color escapes: ^0 to ^9 switch the color of the text that follows.
static bool BuildConsoleColorCode(char code, ImVec4 &color)
{
    static const ImVec4 colors[10] = {
        ImVec4(0.45f, 0.45f, 0.45f, 1.0f), ImVec4(1.00f, 0.30f, 0.30f, 1.0f),
        ImVec4(0.35f, 0.95f, 0.35f, 1.0f), ImVec4(1.00f, 0.90f, 0.30f, 1.0f),
        ImVec4(0.40f, 0.55f, 1.00f, 1.0f), ImVec4(0.30f, 0.90f, 0.95f, 1.0f),
        ImVec4(0.95f, 0.45f, 0.95f, 1.0f), ImVec4(0.92f, 0.92f, 0.92f, 1.0f),
        ImVec4(1.00f, 0.60f, 0.20f, 1.0f), ImVec4(0.60f, 0.60f, 0.62f, 1.0f)
    };
    if (code < '0' || code > '9') return false;
    color = colors[code - '0'];
    return true;
}

static ImVec4 BuildConsoleSeverityColor(BuildConsoleSeverity severity)
{
    switch (severity)
    {
    case BuildConsoleSeverity::Error: return ImVec4(1.00f, 0.38f, 0.38f, 1.0f);
    case BuildConsoleSeverity::Warning: return ImVec4(1.00f, 0.85f, 0.35f, 1.0f);
    case BuildConsoleSeverity::Command: return ImVec4(0.55f, 0.85f, 1.00f, 1.0f);
    default: return ImVec4(0.86f, 0.86f, 0.88f, 1.0f);
    }
}

static void BuildConsoleDrawLine(const BuildConsoleEntry &entry)
{
    ImVec4 color = BuildConsoleSeverityColor(entry.severity);
    const std::string &text = entry.text;
    if (text.find('^') == std::string::npos)
    {
        ImGui::PushStyleColor(ImGuiCol_Text, color);
        ImGui::TextUnformatted(text.c_str(), text.c_str() + text.size());
        ImGui::PopStyleColor();
        return;
    }

    std::size_t start = 0;
    bool first = true;
    const auto flush = [&](std::size_t end)
    {
        if (end <= start) return;
        if (!first) ImGui::SameLine(0.0f, 0.0f);
        ImGui::PushStyleColor(ImGuiCol_Text, color);
        ImGui::TextUnformatted(text.c_str() + start, text.c_str() + end);
        ImGui::PopStyleColor();
        first = false;
    };
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        ImVec4 next;
        if (text[i] == '^' && i + 1 < text.size() && BuildConsoleColorCode(text[i + 1], next))
        {
            flush(i);
            color = next;
            start = i + 2;
            ++i;
        }
    }
    flush(text.size());
    if (first) ImGui::TextUnformatted("");
}
#endif

void BuildDebugOverlay::DrawConsoleWindow()
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    if (!imports_ || !imports_->console || !imports_->world) return;

    const BuildViewport &viewport = imports_->world->viewport;
    const bool embeddedViewport = sharedHostContext_ && !ownsRenderer_;
    const float width = embeddedViewport
        ? static_cast<float>(viewport.width) : ImGui::GetIO().DisplaySize.x;
    const float height = embeddedViewport
        ? static_cast<float>(viewport.height) : ImGui::GetIO().DisplaySize.y;
    const float viewportLeft = embeddedViewport ? static_cast<float>(viewport.x) : 0.0f;
    const float viewportTop = embeddedViewport
        ? ImGui::GetIO().DisplaySize.y - static_cast<float>(viewport.y + viewport.height)
        : 0.0f;
    const float panelHeight = std::max(180.0f, height * 0.5f);
    // Ease out so the panel decelerates as it lands.
    const float remaining = 1.0f - consoleSlide_;
    const float eased = 1.0f - remaining * remaining * remaining;
    ImGui::SetNextWindowPos(
        ImVec2(viewportLeft, viewportTop - panelHeight * (1.0f - eased)), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(width, panelHeight), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

    if (ImGui::Begin("BuildEngine Console", nullptr, flags))
    {
        const ImVec4 consoleBackground = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, consoleBackground);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, consoleBackground);
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, consoleBackground);
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, consoleBackground);

        const ImVec2 origin = ImGui::GetWindowPos();
        ImDrawList *drawList = ImGui::GetWindowDrawList();
        // Red rule along the bottom edge, as in Quake.
        drawList->AddRectFilled(ImVec2(origin.x, origin.y + panelHeight - 3.0f),
                                ImVec2(origin.x + width, origin.y + panelHeight),
                                IM_COL32(190, 40, 40, 255));
        const char *banner = "BuildEngine console - 'help' lists commands";
        const ImVec2 bannerSize = ImGui::CalcTextSize(banner);
        drawList->AddText(ImVec2(origin.x + width - bannerSize.x - 10.0f,
                                 origin.y + panelHeight - bannerSize.y - 8.0f),
                          IM_COL32(150, 150, 160, 255), banner);

        if (!logCacheValid_ || logCacheRevision_ != imports_->console->GetLogRevision())
        {
            logCacheRevision_ = imports_->console->GetLogRevision();
            logCache_ = imports_->console->GetLogEntries();
            logCacheValid_ = true;
        }

        const float inputHeight = ImGui::GetFrameHeightWithSpacing() + 10.0f;
        if (ImGui::BeginChild("ConsoleOutput", ImVec2(0.0f, -inputHeight - 4.0f),
                              ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar))
        {
            const bool wasAtBottom = ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 1.0f;
            if (ImGui::IsKeyPressed(ImGuiKey_PageUp))
                ImGui::SetScrollY(ImGui::GetScrollY() - ImGui::GetWindowHeight() * 0.8f);
            if (ImGui::IsKeyPressed(ImGuiKey_PageDown))
                ImGui::SetScrollY(ImGui::GetScrollY() + ImGui::GetWindowHeight() * 0.8f);

            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(logCache_.size()), ImGui::GetTextLineHeightWithSpacing());
            while (clipper.Step())
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
                    BuildConsoleDrawLine(logCache_[static_cast<std::size_t>(i)]);
            clipper.End();

            if (scrollConsoleToBottom_ || wasAtBottom)
                ImGui::SetScrollHereY(1.0f);
            scrollConsoleToBottom_ = false;
        }
        ImGui::EndChild();

        if (focusCommandInput_ && consoleOpen_)
        {
            ImGui::SetKeyboardFocusHere();
            focusCommandInput_ = false;
        }
        ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.35f, 1.0f), "]");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1.0f);
        const ImGuiInputTextFlags inputFlags = ImGuiInputTextFlags_EnterReturnsTrue |
            ImGuiInputTextFlags_CallbackHistory | ImGuiInputTextFlags_CallbackCompletion;
        if (ImGui::InputText("##ConsoleInput", commandBuffer_.data(), commandBuffer_.size(),
                             inputFlags, InputCallback, this))
        {
            ExecuteInput();
            ImGui::SetKeyboardFocusHere(-1);
        }
        ImGui::PopStyleColor(4);
    }
    ImGui::End();
    ImGui::PopStyleVar();
#endif
}

void BuildDebugOverlay::ExecuteInput()
{
    if (!imports_ || !imports_->console) return;
    const std::string command(commandBuffer_.data());
    if (!command.empty())
    {
        if (commandHistory_.empty() || commandHistory_.back() != command)
        {
            commandHistory_.push_back(command);
            if (commandHistory_.size() > 64) commandHistory_.erase(commandHistory_.begin());
        }
        commandHistoryIndex_ = commandHistory_.size();
        imports_->console->ExecuteLine(command);
    }
    commandBuffer_.fill('\0');
    scrollConsoleToBottom_ = true;
}

void BuildDebugOverlay::CompleteInput()
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    if (!imports_ || !imports_->console) return;
    const std::string_view input(commandBuffer_.data());
    std::vector<BuildConsoleCommand> matches;
    for (const BuildConsoleCommand &command : imports_->console->GetCommands())
    {
        if (command.name.size() >= input.size() &&
            command.name.compare(0, input.size(), input) == 0)
            matches.push_back(command);
    }

    if (matches.size() == 1)
    {
        commandBuffer_.fill('\0');
        const std::string &commandName = matches.front().name;
        const std::size_t copyLength = std::min(commandName.size(), commandBuffer_.size() - 1);
        std::copy_n(commandName.data(), copyLength, commandBuffer_.data());
        if (copyLength + 1 < commandBuffer_.size())
            commandBuffer_[copyLength] = ' ';
    }
    else if (matches.size() > 1)
    {
        imports_->console->AddLog("Commands matching '" + std::string(input) + "':");
        for (const BuildConsoleCommand &command : matches)
            imports_->console->AddLog("  " + command.name + " - " + command.description);
        scrollConsoleToBottom_ = true;
    }
#endif
}

void BuildDebugOverlay::BrowseHistory(int direction)
{
    if (commandHistory_.empty()) return;
    if (direction < 0)
    {
        if (commandHistoryIndex_ > 0) --commandHistoryIndex_;
    }
    else if (commandHistoryIndex_ < commandHistory_.size())
    {
        ++commandHistoryIndex_;
    }

    if (commandHistoryIndex_ >= commandHistory_.size())
        commandBuffer_.fill('\0');
    else
    {
        commandBuffer_.fill('\0');
        const std::string &command = commandHistory_[commandHistoryIndex_];
        std::copy_n(command.data(), std::min(command.size(), commandBuffer_.size() - 1),
                    commandBuffer_.data());
    }
}

#if defined(BUILD_ENGINE_HAS_IMGUI)
int BuildDebugOverlay::InputCallback(ImGuiInputTextCallbackData *data)
{
    auto *overlay = static_cast<BuildDebugOverlay *>(data->UserData);
    if (!overlay) return 0;

    if (data->EventFlag == ImGuiInputTextFlags_CallbackHistory)
    {
        if (data->EventKey == ImGuiKey_UpArrow)
            overlay->BrowseHistory(-1);
        else if (data->EventKey == ImGuiKey_DownArrow)
            overlay->BrowseHistory(1);

        data->DeleteChars(0, data->BufTextLen);
        data->InsertChars(0, overlay->commandBuffer_.data());
    }
    else if (data->EventFlag == ImGuiInputTextFlags_CallbackCompletion)
    {
        overlay->CompleteInput();
        data->DeleteChars(0, data->BufTextLen);
        data->InsertChars(0, overlay->commandBuffer_.data());
        data->CursorPos = data->BufTextLen;
    }
    return 0;
}
#endif

void BuildDebugOverlay::SetHostContext(ImGuiContext *context) noexcept
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    hostContext_ = context;
#else
    (void)context;
#endif
}

bool BuildDebugOverlay::IsAvailable() const noexcept { return available_; }

bool BuildDebugOverlay::IsHostFrameOwner() const noexcept
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    return sharedHostContext_ && ownsRenderer_;
#else
    return false;
#endif
}
bool BuildDebugOverlay::IsConsoleOpen() const noexcept { return consoleOpen_; }
float BuildDebugOverlay::GetConsoleSlide() const noexcept { return consoleSlide_; }
void BuildDebugOverlay::SetConsoleEnabled(bool enabled) noexcept
{
    consoleEnabled_ = enabled;
    if (!enabled)
    {
        consoleOpen_ = false;
        focusCommandInput_ = false;
        consoleSlide_ = 0.0f;
    }
}
void BuildDebugOverlay::SetConsoleOpen(bool open) noexcept
{
    consoleOpen_ = consoleEnabled_ && open;
    focusCommandInput_ = consoleOpen_;
}
void BuildDebugOverlay::ToggleConsole() noexcept { SetConsoleOpen(!consoleOpen_); }
bool BuildDebugOverlay::IsPerformanceVisible() const noexcept { return showPerformance_; }
void BuildDebugOverlay::SetPerformanceVisible(bool visible) noexcept { showPerformance_ = visible; }
void BuildDebugOverlay::TogglePerformance() noexcept { showPerformance_ = !showPerformance_; }
