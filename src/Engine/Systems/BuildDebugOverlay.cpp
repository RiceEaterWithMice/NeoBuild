/**
 * @file BuildDebugOverlay.cpp
 * @brief Draws the developer overlay and displays engine performance information.
 */
#include "BuildDebugOverlay.h"

#include "BuildConsole.h"
#include "../Core/BuildEngineAPI.h"
#include "../Core/BuildWorld.h"
#include "../Platform/BuildPlatform.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string_view>

#if defined(BUILD_ENGINE_HAS_IMGUI)
    #include <imgui.h>
    #include <backends/imgui_impl_opengl3.h>
#endif

#if defined(BUILD_ENGINE_HAS_IMGUI)
#if defined(__APPLE__)
static constexpr const char *BuildImGuiGlslVersion = "#version 150";
#else
static constexpr const char *BuildImGuiGlslVersion = "#version 330 core";
#endif

/**
 * @brief Handles build im gui key for this part of NeoBuild.
 * @param key Key whose state should be checked.
 * @return The build im gui key value.
 */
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
        /**
         * @brief Handles make graphics context current for this part of NeoBuild.
         * @return The make graphics context current value.
         */
        imports.platform->MakeGraphicsContextCurrent())
    {
        /**
         * @brief Handles imgui_checkversion for this part of NeoBuild.
         * @return The imgui_checkversion value.
         */
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO &io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.BackendPlatformName = "BuildEngine";
        ImGui::StyleColorsDark();

        if (ImGui_ImplOpenGL3_Init(BuildImGuiGlslVersion))
        {
            available_ = true;
            if (imports.console)
                /**
                 * @brief Handles add log for this part of NeoBuild.
                 * @return The add log value.
                 */
                imports.console->AddLog("Dear ImGui developer overlay initialized");
        }
        else
        {
            ImGui::DestroyContext();
        }
    }
#endif
    return true;
}

void BuildDebugOverlay::Shutdown() noexcept
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    if (available_)
    {
        /**
         * @brief Handles im gui_impl open gl3_shutdown for this part of NeoBuild.
         * @return The im gui_impl open gl3_shutdown value.
         */
        ImGui_ImplOpenGL3_Shutdown();
        ImGui::DestroyContext();
    }
#endif
    available_ = false;
    consoleOpen_ = false;
    consoleSlide_ = 0.0f;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    logCache_.clear();
    logCacheValid_ = false;
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @return The fill value.
     */
    fpsHistory_.fill(0.0f);
    fpsHistoryIndex_ = 0;
    fpsHistoryCount_ = 0;
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    commandBuffer_.fill('\0');
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    commandHistory_.clear();
    commandHistoryIndex_ = 0;
    BuildModule::Shutdown();
}

bool BuildDebugOverlay::ProcessEvent(const BuildInputEvent &event)
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    if (!available_) return false;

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
            /**
             * @brief Handles add key event for this part of NeoBuild.
             * @param ImGuiMod_Ctrl The im gui mod_ctrl value used by this operation.
             * @param pressed The pressed value used by this operation.
             * @return The add key event value.
             */
            io.AddKeyEvent(ImGuiMod_Ctrl, pressed);
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param key Key whose state should be checked.
         * @return The if value.
         */
        else if (event.key == BuildKey::LeftShift || event.key == BuildKey::RightShift)
            /**
             * @brief Handles add key event for this part of NeoBuild.
             * @param ImGuiMod_Shift The im gui mod_shift value used by this operation.
             * @param pressed The pressed value used by this operation.
             * @return The add key event value.
             */
            io.AddKeyEvent(ImGuiMod_Shift, pressed);
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param key Key whose state should be checked.
         * @return The if value.
         */
        else if (event.key == BuildKey::LeftAlt || event.key == BuildKey::RightAlt)
            /**
             * @brief Handles add key event for this part of NeoBuild.
             * @param ImGuiMod_Alt The im gui mod_alt value used by this operation.
             * @param pressed The pressed value used by this operation.
             * @return The add key event value.
             */
            io.AddKeyEvent(ImGuiMod_Alt, pressed);

        // Some keyboard layouts report the key as text rather than the Grave enum.
        const bool graveKey = event.key == BuildKey::Grave ||
            event.keyCode == 96 || event.keyCode == 126;
        if (pressed && !event.repeat && graveKey)
        {
            /**
             * @brief Handles toggle console for this part of NeoBuild.
             * @return The toggle console value.
             */
            ToggleConsole();
            focusCommandInput_ = consoleOpen_;
            consumed = true;
        }
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param key Key whose state should be checked.
         * @return The if value.
         */
        else if (pressed && consoleOpen_ && event.key == BuildKey::Escape)
        {
            /**
             * @brief Sets the console open to the value supplied by the caller.
             * @param false The false value used by this operation.
             * @return The set console open value.
             */
            SetConsoleOpen(false);
            consumed = true;
        }
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param consoleOpen_ The console open_ value used by this operation.
         * @return The if value.
         */
        else if (consoleOpen_)
        {
            consumed = true;
        }
        break;
    }
    case BuildInputEventType::TextInput:
        /**
         * @brief Handles add input characters utf8 for this part of NeoBuild.
         * @param text The text value used by this operation.
         * @return The add input characters utf8 value.
         */
        io.AddInputCharactersUTF8(event.text);
        consumed = consoleOpen_;
        break;
    case BuildInputEventType::MouseMoved:
        /**
         * @brief Handles add mouse pos event for this part of NeoBuild.
         * @return The add mouse pos event value.
         */
        io.AddMousePosEvent(static_cast<float>(event.mouseX), static_cast<float>(event.mouseY));
        consumed = consoleOpen_;
        break;
    case BuildInputEventType::MouseButtonDown:
    case BuildInputEventType::MouseButtonUp:
    {
        const bool pressed = event.type == BuildInputEventType::MouseButtonDown;
        int button = -1;
        if (event.mouseButton == 1) button = 0;
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param mouseButton The mouse button value used by this operation.
         * @return The if value.
         */
        else if (event.mouseButton == 3) button = 1;
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param mouseButton The mouse button value used by this operation.
         * @return The if value.
         */
        else if (event.mouseButton == 2) button = 2;
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param mouseButton The mouse button value used by this operation.
         * @return The if value.
         */
        else if (event.mouseButton == 4) button = 3;
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param mouseButton The mouse button value used by this operation.
         * @return The if value.
         */
        else if (event.mouseButton == 5) button = 4;
        if (button >= 0) io.AddMouseButtonEvent(button, pressed);
        consumed = consoleOpen_;
        break;
    }
    case BuildInputEventType::MouseWheel:
        /**
         * @brief Handles add mouse wheel event for this part of NeoBuild.
         * @return The add mouse wheel event value.
         */
        io.AddMouseWheelEvent(static_cast<float>(event.wheelX), static_cast<float>(event.wheelY));
        consumed = consoleOpen_;
        break;
    case BuildInputEventType::FocusLost:
        /**
         * @brief Handles add focus event for this part of NeoBuild.
         * @param false The false value used by this operation.
         * @return The add focus event value.
         */
        io.AddFocusEvent(false);
        consumed = consoleOpen_;
        break;
    case BuildInputEventType::FocusGained:
        /**
         * @brief Handles add focus event for this part of NeoBuild.
         * @param true The true value used by this operation.
         * @return The add focus event value.
         */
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
    if (!available_ || !imports_ || !imports_->world) return true;

    if (imports_->platform && !imports_->platform->MakeGraphicsContextCurrent())
        return false;

    ImGuiIO &io = ImGui::GetIO();
    io.DisplaySize = ImVec2(static_cast<float>(imports_->world->viewport.width),
                            static_cast<float>(imports_->world->viewport.height));
    io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
    io.DeltaTime = static_cast<float>(frameDeltaSeconds_);

    /**
     * @brief Handles im gui_impl open gl3_new frame for this part of NeoBuild.
     * @return The im gui_impl open gl3_new frame value.
     */
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    if (showPerformance_) DrawPerformanceWindow();
    if (consoleOpen_ || consoleSlide_ > 0.0f) DrawConsoleWindow();

    ImGui::Render();
    /**
     * @brief Handles im gui_impl open gl3_render draw data for this part of NeoBuild.
     * @return The im gui_impl open gl3_render draw data value.
     */
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
#else
    (void)this;
#endif
    return true;
}

void BuildDebugOverlay::DrawPerformanceWindow()
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    ImGui::SetNextWindowPos(ImVec2(12.0f, 12.0f), ImGuiCond_Always);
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
                             /**
                              * @brief Handles im vec2 for this part of NeoBuild.
                              * @param f The f value used by this operation.
                              * @param f The f value used by this operation.
                              * @return The im vec2 value.
                              */
                             ImVec2(250.0f, 55.0f));
        }
    }
    ImGui::End();
#endif
}

#if defined(BUILD_ENGINE_HAS_IMGUI)
// Quake-style color escapes: ^0 to ^9 switch the color of the text that follows.
/**
 * @brief Handles build console color code for this part of NeoBuild.
 * @param code The code value used by this operation.
 * @param color The color value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool BuildConsoleColorCode(char code, ImVec4 &color)
{
    static const ImVec4 colors[10] = {
        /**
         * @brief Handles im vec4 for this part of NeoBuild.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @return The im vec4 value.
         */
        ImVec4(0.45f, 0.45f, 0.45f, 1.0f), ImVec4(1.00f, 0.30f, 0.30f, 1.0f),
        /**
         * @brief Handles im vec4 for this part of NeoBuild.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @return The im vec4 value.
         */
        ImVec4(0.35f, 0.95f, 0.35f, 1.0f), ImVec4(1.00f, 0.90f, 0.30f, 1.0f),
        /**
         * @brief Handles im vec4 for this part of NeoBuild.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @return The im vec4 value.
         */
        ImVec4(0.40f, 0.55f, 1.00f, 1.0f), ImVec4(0.30f, 0.90f, 0.95f, 1.0f),
        /**
         * @brief Handles im vec4 for this part of NeoBuild.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @return The im vec4 value.
         */
        ImVec4(0.95f, 0.45f, 0.95f, 1.0f), ImVec4(0.92f, 0.92f, 0.92f, 1.0f),
        /**
         * @brief Handles im vec4 for this part of NeoBuild.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @return The im vec4 value.
         */
        ImVec4(1.00f, 0.60f, 0.20f, 1.0f), ImVec4(0.60f, 0.60f, 0.62f, 1.0f)
    };
    if (code < '0' || code > '9') return false;
    color = colors[code - '0'];
    return true;
}

/**
 * @brief Handles build console severity color for this part of NeoBuild.
 * @param severity The severity value used by this operation.
 * @return The build console severity color value.
 */
static ImVec4 BuildConsoleSeverityColor(BuildConsoleSeverity severity)
{
    switch (severity)
    {
    /**
     * @brief Handles im vec4 for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @return The im vec4 value.
     */
    case BuildConsoleSeverity::Error: return ImVec4(1.00f, 0.38f, 0.38f, 1.0f);
    /**
     * @brief Handles im vec4 for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @return The im vec4 value.
     */
    case BuildConsoleSeverity::Warning: return ImVec4(1.00f, 0.85f, 0.35f, 1.0f);
    /**
     * @brief Handles im vec4 for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @return The im vec4 value.
     */
    case BuildConsoleSeverity::Command: return ImVec4(0.55f, 0.85f, 1.00f, 1.0f);
    /**
     * @brief Handles im vec4 for this part of NeoBuild.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @return The im vec4 value.
     */
    default: return ImVec4(0.86f, 0.86f, 0.88f, 1.0f);
    }
}

/**
 * @brief Handles build console draw line for this part of NeoBuild.
 * @param entry The entry value used by this operation.
 */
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
            /**
             * @brief Handles flush for this part of NeoBuild.
             * @param i The i value used by this operation.
             * @return The flush value.
             */
            flush(i);
            color = next;
            start = i + 2;
            ++i;
        }
    }
    /**
     * @brief Handles flush for this part of NeoBuild.
     * @return The flush value.
     */
    flush(text.size());
    if (first) ImGui::TextUnformatted("");
}
#endif

void BuildDebugOverlay::DrawConsoleWindow()
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    if (!imports_ || !imports_->console || !imports_->world) return;

    const float width = static_cast<float>(imports_->world->viewport.width);
    const float height = static_cast<float>(imports_->world->viewport.height);
    const float panelHeight = std::max(180.0f, height * 0.5f);
    // Ease out so the panel decelerates as it lands.
    const float remaining = 1.0f - consoleSlide_;
    const float eased = 1.0f - remaining * remaining * remaining;
    ImGui::SetNextWindowPos(ImVec2(0.0f, -panelHeight * (1.0f - eased)), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(width, panelHeight), ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.03f, 0.03f, 0.06f, 0.94f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_NavCursor, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

    if (ImGui::Begin("BuildEngine Console", nullptr, flags))
    {
        const ImVec2 origin = ImGui::GetWindowPos();
        ImDrawList *drawList = ImGui::GetWindowDrawList();
        // Red rule along the bottom edge, as in Quake.
        /**
         * @brief Handles add rect filled for this part of NeoBuild.
         * @return The add rect filled value.
         */
        drawList->AddRectFilled(ImVec2(origin.x, origin.y + panelHeight - 3.0f),
                                /**
                                 * @brief Handles im vec2 for this part of NeoBuild.
                                 * @param width Width in pixels.
                                 * @param panelHeight The panel height value used by this operation.
                                 * @return The im vec2 value.
                                 */
                                ImVec2(origin.x + width, origin.y + panelHeight),
                                /**
                                 * @brief Handles im_col32 for this part of NeoBuild.
                                 * @return The im_col32 value.
                                 */
                                IM_COL32(190, 40, 40, 255));
        const char *banner = "BuildEngine console - 'help' lists commands";
        const ImVec2 bannerSize = ImGui::CalcTextSize(banner);
        /**
         * @brief Handles add text for this part of NeoBuild.
         * @param banner The banner value used by this operation.
         * @return The add text value.
         */
        drawList->AddText(ImVec2(origin.x + width - bannerSize.x - 10.0f,
                                 origin.y + panelHeight - bannerSize.y - 8.0f),
                          /**
                           * @brief Handles im_col32 for this part of NeoBuild.
                           * @return The im_col32 value.
                           */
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
            /**
             * @brief Handles begin for this part of NeoBuild.
             * @return The begin value.
             */
            clipper.Begin(static_cast<int>(logCache_.size()), ImGui::GetTextLineHeightWithSpacing());
            while (clipper.Step())
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
                    /**
                     * @brief Handles build console draw line for this part of NeoBuild.
                     * @param logCache_ The log cache_ value used by this operation.
                     * @return The build console draw line value.
                     */
                    BuildConsoleDrawLine(logCache_[static_cast<std::size_t>(i)]);
            /**
             * @brief Handles end for this part of NeoBuild.
             * @return The end value.
             */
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
            /**
             * @brief Handles execute input for this part of NeoBuild.
             * @return The execute input value.
             */
            ExecuteInput();
            ImGui::SetKeyboardFocusHere(-1);
        }
    }
    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(5);
#endif
}

void BuildDebugOverlay::ExecuteInput()
{
    if (!imports_ || !imports_->console) return;
    /**
     * @brief Handles command for this part of NeoBuild.
     * @return The command value.
     */
    const std::string command(commandBuffer_.data());
    if (!command.empty())
    {
        if (commandHistory_.empty() || commandHistory_.back() != command)
        {
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param command Console command to register or run.
             * @return The push_back value.
             */
            commandHistory_.push_back(command);
            if (commandHistory_.size() > 64) commandHistory_.erase(commandHistory_.begin());
        }
        commandHistoryIndex_ = commandHistory_.size();
        /**
         * @brief Handles execute line for this part of NeoBuild.
         * @param command Console command to register or run.
         * @return The execute line value.
         */
        imports_->console->ExecuteLine(command);
    }
    /**
     * @brief Handles fill for this part of NeoBuild.
     * @return The fill value.
     */
    commandBuffer_.fill('\0');
    scrollConsoleToBottom_ = true;
}

void BuildDebugOverlay::CompleteInput()
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    if (!imports_ || !imports_->console) return;
    /**
     * @brief Handles input for this part of NeoBuild.
     * @return The input value.
     */
    const std::string_view input(commandBuffer_.data());
    std::vector<BuildConsoleCommand> matches;
    for (const BuildConsoleCommand &command : imports_->console->GetCommands())
    {
        if (command.name.size() >= input.size() &&
            /**
             * @brief Handles compare for this part of NeoBuild.
             * @param input Input event or data to process.
             * @return The compare value.
             */
            command.name.compare(0, input.size(), input) == 0)
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param command Console command to register or run.
             * @return The push_back value.
             */
            matches.push_back(command);
    }

    if (matches.size() == 1)
    {
        std::strncpy(commandBuffer_.data(), matches.front().name.c_str(), commandBuffer_.size() - 1);
        const std::size_t length = std::strlen(commandBuffer_.data());
        if (length + 1 < commandBuffer_.size())
        {
            commandBuffer_[length] = ' ';
            commandBuffer_[length + 1] = '\0';
        }
    }
    /**
     * @brief Handles if for this part of NeoBuild.
     * @return The if value.
     */
    else if (matches.size() > 1)
    {
        /**
         * @brief Handles add log for this part of NeoBuild.
         * @return The add log value.
         */
        imports_->console->AddLog("Commands matching '" + std::string(input) + "':");
        for (const BuildConsoleCommand &command : matches)
            /**
             * @brief Handles add log for this part of NeoBuild.
             * @param description The description value used by this operation.
             * @return The add log value.
             */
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
    /**
     * @brief Handles if for this part of NeoBuild.
     * @return The if value.
     */
    else if (commandHistoryIndex_ < commandHistory_.size())
    {
        ++commandHistoryIndex_;
    }

    if (commandHistoryIndex_ >= commandHistory_.size())
        /**
         * @brief Handles fill for this part of NeoBuild.
         * @return The fill value.
         */
        commandBuffer_.fill('\0');
    else
    {
        /**
         * @brief Handles fill for this part of NeoBuild.
         * @return The fill value.
         */
        commandBuffer_.fill('\0');
        const std::string &command = commandHistory_[commandHistoryIndex_];
        std::copy_n(command.data(), std::min(command.size(), commandBuffer_.size() - 1),
                    /**
                     * @brief Handles data for this part of NeoBuild.
                     * @return The data value.
                     */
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
            /**
             * @brief Handles browse history for this part of NeoBuild.
             * @return The browse history value.
             */
            overlay->BrowseHistory(-1);
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param EventKey The event key value used by this operation.
         * @return The if value.
         */
        else if (data->EventKey == ImGuiKey_DownArrow)
            /**
             * @brief Handles browse history for this part of NeoBuild.
             * @return The browse history value.
             */
            overlay->BrowseHistory(1);

        /**
         * @brief Handles delete chars for this part of NeoBuild.
         * @param BufTextLen The buf text len value used by this operation.
         * @return The delete chars value.
         */
        data->DeleteChars(0, data->BufTextLen);
        /**
         * @brief Handles insert chars for this part of NeoBuild.
         * @return The insert chars value.
         */
        data->InsertChars(0, overlay->commandBuffer_.data());
    }
    /**
     * @brief Handles if for this part of NeoBuild.
     * @param EventFlag The event flag value used by this operation.
     * @return The if value.
     */
    else if (data->EventFlag == ImGuiInputTextFlags_CallbackCompletion)
    {
        /**
         * @brief Handles complete input for this part of NeoBuild.
         * @return The complete input value.
         */
        overlay->CompleteInput();
        /**
         * @brief Handles delete chars for this part of NeoBuild.
         * @param BufTextLen The buf text len value used by this operation.
         * @return The delete chars value.
         */
        data->DeleteChars(0, data->BufTextLen);
        /**
         * @brief Handles insert chars for this part of NeoBuild.
         * @return The insert chars value.
         */
        data->InsertChars(0, overlay->commandBuffer_.data());
        data->CursorPos = data->BufTextLen;
    }
    return 0;
}
#endif

bool BuildDebugOverlay::IsAvailable() const noexcept { return available_; }
bool BuildDebugOverlay::IsConsoleOpen() const noexcept { return consoleOpen_; }
float BuildDebugOverlay::GetConsoleSlide() const noexcept { return consoleSlide_; }
void BuildDebugOverlay::SetConsoleOpen(bool open) noexcept
{
    consoleOpen_ = open;
    focusCommandInput_ = open;
}
void BuildDebugOverlay::ToggleConsole() noexcept { SetConsoleOpen(!consoleOpen_); }
bool BuildDebugOverlay::IsPerformanceVisible() const noexcept { return showPerformance_; }
void BuildDebugOverlay::SetPerformanceVisible(bool visible) noexcept { showPerformance_ = visible; }
void BuildDebugOverlay::TogglePerformance() noexcept { showPerformance_ = !showPerformance_; }
