#pragma once

#include "../Core/BuildExport.h"
#include "../Core/BuildModule.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

enum class BuildConsoleSeverity : std::uint8_t
{
    Info,
    Warning,
    Error,
    // The echo of a line typed into the console.
    Command
};

struct BuildConsoleEntry
{
    BuildConsoleSeverity severity = BuildConsoleSeverity::Info;
    std::string text;
};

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

    BuildConsole();
    ~BuildConsole() override;

    void Shutdown() noexcept override;

    bool RegisterCommand(std::string name, std::string description, Command command);
    bool UnregisterCommand(std::string_view name);
    bool ExecuteLine(std::string_view line);

    // A message without an explicit severity is classified by its wording, so
    // "could not open X" is shown as an error and "warning: ..." as a warning.
    void AddLog(std::string_view message);
    void AddLog(BuildConsoleSeverity severity, std::string_view message);
    void ClearLog();
    std::vector<std::string> GetLogLines() const;
    std::vector<BuildConsoleEntry> GetLogEntries() const;
    // Changes whenever the log does, so a viewer can cache GetLogEntries().
    std::uint64_t GetLogRevision() const noexcept;

    // Chooses Warning or Error from common wording; everything else is Info.
    // Text that arrived on stderr is at least a Warning.
    static BuildConsoleSeverity ClassifyText(std::string_view text, bool fromErrorStream = false);

    // Copies everything the process writes to stdout and stderr into the log
    // while still forwarding it to the original destination. On POSIX systems
    // this redirects the file descriptors, so printf and library output are
    // included; elsewhere only std::cout and std::cerr are captured.
    bool CaptureStandardStreams();
    void ReleaseStandardStreams() noexcept;
    bool IsCapturingStandardStreams() const noexcept;
    std::vector<BuildConsoleCommand> GetCommands() const;

private:
    struct CommandEntry
    {
        std::string description;
        Command callback;
    };

    static std::string NormalizeName(std::string_view name);
    static bool Tokenize(std::string_view line, Arguments &arguments, std::string &error);

    struct StreamCapture;

    mutable std::mutex mutex_;
    std::map<std::string, CommandEntry> commands_;
    std::vector<BuildConsoleEntry> logEntries_;
    std::uint64_t logRevision_ = 0;
    std::size_t maximumLogLines_ = 4096;
    std::unique_ptr<StreamCapture> capture_;
};
