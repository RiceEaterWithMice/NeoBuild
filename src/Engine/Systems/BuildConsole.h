#pragma once

#include "../Core/BuildExport.h"
#include "../Core/BuildModule.h"

#include <cstddef>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

struct BuildConsoleCommand
{
    std::string name;
    std::string description;
};

// The console belongs to the engine. Game modules can add commands without
// owning the window, input system or rendering code.
class BUILD_ENGINE_API BuildConsole final : public BuildModule
{
public:
    using Arguments = std::vector<std::string>;
    using Command = std::function<void(const Arguments &)>;

    void Shutdown() noexcept override;

    bool RegisterCommand(std::string name, std::string description, Command command);
    bool UnregisterCommand(std::string_view name);
    bool ExecuteLine(std::string_view line);

    void AddLog(std::string_view message);
    void ClearLog();
    std::vector<std::string> GetLogLines() const;
    std::vector<BuildConsoleCommand> GetCommands() const;

private:
    struct CommandEntry
    {
        std::string description;
        Command callback;
    };

    static std::string NormalizeName(std::string_view name);
    static bool Tokenize(std::string_view line, Arguments &arguments, std::string &error);

    mutable std::mutex mutex_;
    std::map<std::string, CommandEntry> commands_;
    std::vector<std::string> logLines_;
    std::size_t maximumLogLines_ = 1024;
};
