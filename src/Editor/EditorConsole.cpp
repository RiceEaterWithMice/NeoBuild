#include "EditorUi.h"

#include <algorithm>
#include <cstdio>

void EditorUi::SetConsole(BuildConsole *console)
{
    if (console_ == console) return;
    if (console_)
        for (const std::string &name : registeredConsoleCommands_)
            console_->UnregisterCommand(name);
    registeredConsoleCommands_.clear();
    console_ = console;
    if (!console_) return;

    if (console_->RegisterCommand("help", "List available editor console commands",
        [console](const BuildConsole::Arguments &)
        {
            for (const BuildConsoleCommand &command : console->GetCommands())
                console->AddLog(command.name + " - " + command.description);
        }))
        registeredConsoleCommands_.push_back("help");

    if (console_->RegisterCommand("clear", "Clear the console output",
        [console](const BuildConsole::Arguments &) { console->ClearLog(); }))
        registeredConsoleCommands_.push_back("clear");

    if (console_->RegisterCommand("map_check", "Validate the current map",
        [this, console](const BuildConsole::Arguments &)
        {
            problems_ = doc_.Validate();
            showProblems_ = !problems_.empty();
            console->AddLog(problems_.empty() ? "Map check passed" :
                "Map check found " + std::to_string(problems_.size()) + " problem(s)");
            for (const std::string &problem : problems_)
                console->AddLog(BuildConsoleSeverity::Warning, problem);
        }))
        registeredConsoleCommands_.push_back("map_check");

    console_->AddLog("Editor console ready. Type 'help' for commands.");
}

void EditorUi::DrawConsole()
{
    if (!console_)
    {
        ImGui::TextUnformatted("The engine console is not available.");
        return;
    }
    if (consoleLogRevision_ != console_->GetLogRevision())
    {
        consoleLogRevision_ = console_->GetLogRevision();
        consoleLogCache_ = console_->GetLogEntries();
        std::string text;
        for (const BuildConsoleEntry &entry : consoleLogCache_)
        {
            text += entry.text;
            text.push_back('\n');
        }
        consoleTextBuffer_.assign(text.begin(), text.end());
        consoleTextBuffer_.push_back('\0');
    }
    if (consoleTextBuffer_.empty()) consoleTextBuffer_.push_back('\0');

    if (ImGui::Button("Copy all"))
        ImGui::SetClipboardText(consoleTextBuffer_.data());
    ImGui::SameLine();
    ImGui::TextDisabled("Select text or press Ctrl+A, Ctrl+C");

    ImGui::SetNextItemWidth(-1.0f);
    const float logHeight = std::max(48.0f, ImGui::GetContentRegionAvail().y -
        ImGui::GetFrameHeightWithSpacing() - 6.0f);
    ImGui::InputTextMultiline("##ConsoleOutput", consoleTextBuffer_.data(),
        consoleTextBuffer_.size(), ImVec2(0.0f, logHeight),
        ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_NoHorizontalScroll);

    if (focusConsoleInput_)
    {
        ImGui::SetKeyboardFocusHere();
        focusConsoleInput_ = false;
    }
    ImGui::SetNextItemWidth(-1.0f);
    const ImGuiInputTextFlags inputFlags = ImGuiInputTextFlags_EnterReturnsTrue |
        ImGuiInputTextFlags_CallbackHistory | ImGuiInputTextFlags_CallbackCompletion;
    if (ImGui::InputText("##EditorConsoleInput", consoleInput_.data(), consoleInput_.size(),
        inputFlags, ConsoleInputCallback, this))
    {
        const std::string command(consoleInput_.data());
        if (!command.empty())
        {
            if (consoleHistory_.empty() || consoleHistory_.back() != command)
                consoleHistory_.push_back(command);
            consoleHistoryIndex_ = consoleHistory_.size();
            console_->ExecuteLine(command);
        }
        consoleInput_.fill('\0');
        consoleScrollToBottom_ = true;
        ImGui::SetKeyboardFocusHere(-1);
    }
}

void EditorUi::BrowseConsoleHistory(int direction)
{
    if (consoleHistory_.empty()) return;
    if (direction < 0)
    {
        if (consoleHistoryIndex_ > 0) --consoleHistoryIndex_;
    } else if (consoleHistoryIndex_ < consoleHistory_.size())
    {
        ++consoleHistoryIndex_;
    }

    consoleInput_.fill('\0');
    if (consoleHistoryIndex_ < consoleHistory_.size())
    {
        const std::string &command = consoleHistory_[consoleHistoryIndex_];
        std::copy_n(command.data(),
            std::min(command.size(), consoleInput_.size() - 1), consoleInput_.data());
    }
}

int EditorUi::ConsoleInputCallback(ImGuiInputTextCallbackData *data)
{
    auto *ui = static_cast<EditorUi *>(data->UserData);
    if (!ui) return 0;

    if (data->EventFlag == ImGuiInputTextFlags_CallbackHistory)
    {
        if (data->EventKey == ImGuiKey_UpArrow) ui->BrowseConsoleHistory(-1);
        else if (data->EventKey == ImGuiKey_DownArrow) ui->BrowseConsoleHistory(1);
        data->DeleteChars(0, data->BufTextLen);
        data->InsertChars(0, ui->consoleInput_.data());
    } else if (data->EventFlag == ImGuiInputTextFlags_CallbackCompletion)
    {
        if (!ui->console_) return 0;
        const std::string prefix(ui->consoleInput_.data());
        std::vector<BuildConsoleCommand> matches;
        for (const BuildConsoleCommand &command : ui->console_->GetCommands())
            if (command.name.size() >= prefix.size() &&
                command.name.compare(0, prefix.size(), prefix) == 0)
                matches.push_back(command);
        if (matches.size() == 1)
            std::snprintf(ui->consoleInput_.data(), ui->consoleInput_.size(),
                "%s ", matches.front().name.c_str());
        else if (matches.size() > 1)
        {
            ui->console_->AddLog("Commands matching '" + prefix + "':");
            for (const BuildConsoleCommand &command : matches)
                ui->console_->AddLog("  " + command.name + " - " + command.description);
            ui->consoleScrollToBottom_ = true;
        }
        data->DeleteChars(0, data->BufTextLen);
        data->InsertChars(0, ui->consoleInput_.data());
        data->CursorPos = data->BufTextLen;
    }
    return 0;
}
