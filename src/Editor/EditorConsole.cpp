/**
 * @file EditorConsole.cpp
 * @brief Runs commands entered in the editor console and displays engine log output.
 */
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
    }

    ImGui::BeginChild("ConsoleOutput", ImVec2(0.0f, -ImGui::GetFrameHeightWithSpacing() - 6.0f),
        ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);
    const bool wasAtBottom =
        ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 1.0f;
    for (const BuildConsoleEntry &entry : consoleLogCache_)
    {
        
        ImVec4 color(0.86f, 0.86f, 0.88f, 1.0f);
        if (entry.severity == BuildConsoleSeverity::Warning)
            color = ImVec4(1.0f, 0.82f, 0.32f, 1.0f);
        
        else if (entry.severity == BuildConsoleSeverity::Error)
            color = ImVec4(1.0f, 0.38f, 0.38f, 1.0f);
        
        else if (entry.severity == BuildConsoleSeverity::Command)
            color = ImVec4(0.52f, 0.82f, 1.0f, 1.0f);
        ImGui::TextColored(color, "%s", entry.text.c_str());
    }
    if (consoleScrollToBottom_ || wasAtBottom)
        ImGui::SetScrollHereY(1.0f);
    consoleScrollToBottom_ = false;
    ImGui::EndChild();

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
