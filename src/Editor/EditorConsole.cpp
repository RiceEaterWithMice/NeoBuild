#include "EditorUi.h"

#include <algorithm>
#include <cctype>
#include <cstdio>

void EditorUi::SetConsole(BuildConsole *console)
{
    if (console_ == console) return;
    if (console_)
        for (const std::string &name : registeredConsoleCommands_)
            console_->UnregisterCommand(name);
    registeredConsoleCommands_.clear();
    console_ = console;
    consoleLogRevision_ = 0;
    consoleTextBuffer_.clear();
    if (!console_) return;

    if (console_->RegisterCommand("help", "List available console commands",
        [this, console](const BuildConsole::Arguments &)
        {
            for (const BuildConsoleCommand &command : GetConsoleCommands())
                console->AddLog(command.name + " - " + command.description);
        }))
        registeredConsoleCommands_.push_back("help");

    if (console_->RegisterCommand("clear", "Clear both console logs",
        [this, console](const BuildConsole::Arguments &)
        {
            console->ClearLog();
            if (additionalConsole_ && additionalConsole_ != console)
                additionalConsole_->ClearLog();
        }))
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

void EditorUi::SetAdditionalConsole(BuildConsole *console)
{
    additionalConsole_ = console == console_ ? nullptr : console;
    consoleLogRevision_ = 0;
    additionalConsoleLogRevision_ = 0;
    consoleTextBuffer_.clear();
}

void EditorUi::ToggleConsole() noexcept
{
    if (IsConsoleOpen())
    {
        consoleTabSelected_ = false;
        selectConsoleTab_ = false;
        selectMessagesTab_ = true;
        focusConsoleInput_ = false;
        return;
    }

    showOutput_ = true;
    consoleTabSelected_ = true;
    selectMessagesTab_ = false;
    selectConsoleTab_ = true;
    focusConsoleInput_ = true;
}

std::vector<BuildConsoleCommand> EditorUi::GetConsoleCommands() const
{
    std::vector<BuildConsoleCommand> commands =
        console_ ? console_->GetCommands() : std::vector<BuildConsoleCommand>{};
    if (additionalConsole_ && additionalConsole_ != console_)
    {
        for (const BuildConsoleCommand &command : additionalConsole_->GetCommands())
        {
            const bool alreadyPresent = std::any_of(commands.begin(), commands.end(),
                [&command](const BuildConsoleCommand &existing)
                {
                    return existing.name == command.name;
                });
            if (!alreadyPresent) commands.push_back(command);
        }
    }
    std::sort(commands.begin(), commands.end(),
        [](const BuildConsoleCommand &left, const BuildConsoleCommand &right)
        {
            return left.name < right.name;
        });
    return commands;
}

void EditorUi::ExecuteConsoleCommand(const std::string &command)
{
    const auto first = std::find_if_not(command.begin(), command.end(),
        [](unsigned char character) { return std::isspace(character) != 0; });
    if (first == command.end())
    {
        if (console_) console_->ExecuteLine(command);
        else if (additionalConsole_) additionalConsole_->ExecuteLine(command);
        return;
    }

    const auto last = std::find_if(first, command.end(),
        [](unsigned char character) { return std::isspace(character) != 0; });
    std::string name(first, last);
    std::transform(name.begin(), name.end(), name.begin(),
        [](unsigned char character) { return static_cast<char>(std::tolower(character)); });

    const auto hasCommand = [&name](BuildConsole *source)
    {
        if (!source) return false;
        const std::vector<BuildConsoleCommand> commands = source->GetCommands();
        return std::any_of(commands.begin(), commands.end(),
            [&name](const BuildConsoleCommand &entry) { return entry.name == name; });
    };

    if (hasCommand(console_)) console_->ExecuteLine(command);
    else if (hasCommand(additionalConsole_)) additionalConsole_->ExecuteLine(command);
    else if (console_) console_->ExecuteLine(command);
    else if (additionalConsole_) additionalConsole_->ExecuteLine(command);
}

void EditorUi::DrawConsole()
{
    if (!console_ && !additionalConsole_)
    {
        ImGui::TextUnformatted("The engine console is not available.");
        return;
    }

    const std::uint64_t primaryRevision = console_ ? console_->GetLogRevision() : 0;
    const std::uint64_t additionalRevision =
        additionalConsole_ && additionalConsole_ != console_
            ? additionalConsole_->GetLogRevision() : 0;
    if (consoleLogRevision_ != primaryRevision ||
        additionalConsoleLogRevision_ != additionalRevision)
    {
        consoleLogRevision_ = primaryRevision;
        additionalConsoleLogRevision_ = additionalRevision;
        std::string text;
        if (console_)
        {
            consoleLogCache_ = console_->GetLogEntries();
            for (const BuildConsoleEntry &entry : consoleLogCache_)
            {
                text += entry.text;
                text.push_back('\n');
            }
        }
        if (additionalConsole_ && additionalConsole_ != console_)
        {
            const std::vector<BuildConsoleEntry> additionalEntries =
                additionalConsole_->GetLogEntries();
            for (const BuildConsoleEntry &entry : additionalEntries)
            {
                text += "[Game] ";
                text += entry.text;
                text.push_back('\n');
            }
        }
        consoleTextBuffer_.assign(text.begin(), text.end());
        consoleTextBuffer_.push_back('\0');
    }
    if (consoleTextBuffer_.empty()) consoleTextBuffer_.push_back('\0');

    const ImVec4 panelBackground = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, panelBackground);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, panelBackground);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, panelBackground);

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
    ImGui::SetNextItemWidth(-92.0f);
    const ImGuiInputTextFlags inputFlags = ImGuiInputTextFlags_EnterReturnsTrue |
        ImGuiInputTextFlags_CallbackHistory | ImGuiInputTextFlags_CallbackCompletion;
    if (ImGui::InputText("##EditorConsoleInput", consoleInput_.data(), consoleInput_.size(),
        inputFlags, ConsoleInputCallback, this))
    {
        const std::string line(consoleInput_.data());
        if (!line.empty())
        {
            if (consoleHistory_.empty() || consoleHistory_.back() != line)
                consoleHistory_.push_back(line);
            consoleHistoryIndex_ = consoleHistory_.size();
            ExecuteConsoleCommand(line);
        }
        consoleInput_.fill('\0');
        consoleScrollToBottom_ = true;
        ImGui::SetKeyboardFocusHere(-1);
    }
    ImGui::PopStyleColor(3);
    ImGui::SameLine();
    if (ImGui::Button("Copy all"))
        ImGui::SetClipboardText(consoleTextBuffer_.data());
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
        if (!ui->console_ && !ui->additionalConsole_) return 0;
        const std::string prefix(ui->consoleInput_.data());
        std::vector<BuildConsoleCommand> matches;
        for (const BuildConsoleCommand &command : ui->GetConsoleCommands())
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
