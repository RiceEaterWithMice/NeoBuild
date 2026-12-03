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
        ImGui_ImplOpenGL3_Shutdown();
        ImGui::DestroyContext();
    }
#endif
    available_ = false;
    consoleOpen_ = false;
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
            io.AddKeyEvent(ImGuiMod_Ctrl, pressed);
        else if (event.key == BuildKey::LeftShift || event.key == BuildKey::RightShift)
            io.AddKeyEvent(ImGuiMod_Shift, pressed);
        else if (event.key == BuildKey::LeftAlt || event.key == BuildKey::RightAlt)
            io.AddKeyEvent(ImGuiMod_Alt, pressed);

        // Some keyboard layouts report the key as text rather than the Grave enum.
        const bool graveKey = event.key == BuildKey::Grave ||
            event.keyCode == 96 || event.keyCode == 126;
        if (pressed && !event.repeat && graveKey)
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

    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    if (showPerformance_) DrawPerformanceWindow();
    if (consoleOpen_) DrawConsoleWindow();

    ImGui::Render();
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
                             ImVec2(250.0f, 55.0f));
        }
    }
    ImGui::End();
#endif
}

void BuildDebugOverlay::DrawConsoleWindow()
{
#if defined(BUILD_ENGINE_HAS_IMGUI)
    if (!imports_ || !imports_->console || !imports_->world) return;

    const float width = static_cast<float>(imports_->world->viewport.width);
    const float height = static_cast<float>(imports_->world->viewport.height);
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(width, std::max(180.0f, height * 0.68f)), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.92f);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse;

    if (ImGui::Begin("BuildEngine Console", nullptr, flags))
    {
        ImGui::TextUnformatted("BuildEngine console - type 'help' for commands, ESC or ~ to close");
        ImGui::Separator();

        const float inputHeight = ImGui::GetFrameHeightWithSpacing() + 8.0f;
        if (ImGui::BeginChild("ConsoleOutput", ImVec2(0.0f, -inputHeight),
                              ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar))
        {
            const std::vector<std::string> lines = imports_->console->GetLogLines();
            for (const std::string &line : lines)
                ImGui::TextUnformatted(line.c_str());
            if (scrollConsoleToBottom_ || ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
                ImGui::SetScrollHereY(1.0f);
            scrollConsoleToBottom_ = false;
        }
        ImGui::EndChild();

        if (focusCommandInput_)
        {
            ImGui::SetKeyboardFocusHere();
            focusCommandInput_ = false;
        }
        ImGui::SetNextItemWidth(-1.0f);
        const ImGuiInputTextFlags inputFlags = ImGuiInputTextFlags_EnterReturnsTrue |
            ImGuiInputTextFlags_CallbackHistory | ImGuiInputTextFlags_CallbackCompletion;
        if (ImGui::InputText("] ", commandBuffer_.data(), commandBuffer_.size(),
                             inputFlags, InputCallback, this))
        {
            ExecuteInput();
            ImGui::SetKeyboardFocusHere(-1);
        }
    }
    ImGui::End();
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
        std::strncpy(commandBuffer_.data(), matches.front().name.c_str(), commandBuffer_.size() - 1);
        const std::size_t length = std::strlen(commandBuffer_.data());
        if (length + 1 < commandBuffer_.size())
        {
            commandBuffer_[length] = ' ';
            commandBuffer_[length + 1] = '\0';
        }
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

bool BuildDebugOverlay::IsAvailable() const noexcept { return available_; }
bool BuildDebugOverlay::IsConsoleOpen() const noexcept { return consoleOpen_; }
void BuildDebugOverlay::SetConsoleOpen(bool open) noexcept
{
    consoleOpen_ = open;
    focusCommandInput_ = open;
}
void BuildDebugOverlay::ToggleConsole() noexcept { SetConsoleOpen(!consoleOpen_); }
bool BuildDebugOverlay::IsPerformanceVisible() const noexcept { return showPerformance_; }
void BuildDebugOverlay::SetPerformanceVisible(bool visible) noexcept { showPerformance_ = visible; }
void BuildDebugOverlay::TogglePerformance() noexcept { showPerformance_ = !showPerformance_; }
