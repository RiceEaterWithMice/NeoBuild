/**
 * @file BuildConsole.h
 * @brief Stores console commands and log messages and runs commands entered by the user.
 */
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

/**
 * @brief Lists the values used for build console severity.
 */
enum class BuildConsoleSeverity : std::uint8_t
{
    Info,
    Warning,
    Error,
    // The echo of a line typed into the console.
    Command
};

/**
 * @brief Stores the build console entry data used by this part of NeoBuild.
 */
struct BuildConsoleEntry
{
    BuildConsoleSeverity severity = BuildConsoleSeverity::Info;
    std::string text;
};

/**
 * @brief Stores the build console command data used by this part of NeoBuild.
 */
struct BuildConsoleCommand
{
    std::string name;
    std::string description;
};

// The console belongs to the engine. Game modules can add commands without
// owning the window, input system or rendering code.
/**
 * @brief Stores console commands and log messages and runs commands entered by the user.
 */
class BUILD_ENGINE_API BuildConsole final : public BuildModule
{
public:
    using Arguments = std::vector<std::string>;
    using Command = std::function<void(const Arguments &)>;

    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildConsole();
    /**
     * @brief Releases the resources owned by this object.
     */
    ~BuildConsole() override;

    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept override;

    /**
     * @brief Makes command available to other parts of the engine.
     * @param name Name of the item to find.
     * @param description The description value used by this operation.
     * @param command Console command to register or run.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RegisterCommand(std::string name, std::string description, Command command);
    /**
     * @brief Handles unregister command for this object.
     * @param name Name of the item to find.
     * @return true when the operation succeeds; otherwise false.
     */
    bool UnregisterCommand(std::string_view name);
    /**
     * @brief Handles execute line for this object.
     * @param line The line value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ExecuteLine(std::string_view line);

    // A message without an explicit severity is classified by its wording, so
    // "could not open X" is shown as an error and "warning: ..." as a warning.
    /**
     * @brief Handles add log for this object.
     * @param message Message to send or display.
     */
    void AddLog(std::string_view message);
    /**
     * @brief Handles add log for this object.
     * @param severity The severity value used by this operation.
     * @param message Message to send or display.
     */
    void AddLog(BuildConsoleSeverity severity, std::string_view message);
    /**
     * @brief Clears log and removes its previous state.
     */
    void ClearLog();
    /**
     * @brief Returns the current log lines.
     * @return The log lines value.
     */
    std::vector<std::string> GetLogLines() const;
    /**
     * @brief Returns the current log entries.
     * @return The log entries value.
     */
    std::vector<BuildConsoleEntry> GetLogEntries() const;
    // Changes whenever the log does, so a viewer can cache GetLogEntries().
    /**
     * @brief Returns the current log revision.
     * @return The log revision value.
     */
    std::uint64_t GetLogRevision() const noexcept;

    // Chooses Warning or Error from common wording; everything else is Info.
    // Text that arrived on stderr is at least a Warning.
    /**
     * @brief Handles classify text for this object.
     * @param text The text value used by this operation.
     * @param fromErrorStream The from error stream value used by this operation.
     * @return The classify text value.
     */
    static BuildConsoleSeverity ClassifyText(std::string_view text, bool fromErrorStream = false);

    // Copies everything the process writes to stdout and stderr into the log
    // while still forwarding it to the original destination. On POSIX systems
    // this redirects the file descriptors, so printf and library output are
    // included; elsewhere only std::cout and std::cerr are captured.
    /**
     * @brief Handles capture standard streams for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool CaptureStandardStreams();
    /**
     * @brief Handles release standard streams for this object.
     */
    void ReleaseStandardStreams() noexcept;
    /**
     * @brief Checks whether capturing standard streams is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsCapturingStandardStreams() const noexcept;
    /**
     * @brief Returns the current commands.
     * @return The commands value.
     */
    std::vector<BuildConsoleCommand> GetCommands() const;

private:
    /**
     * @brief Stores the command entry data used by this part of NeoBuild.
     */
    struct CommandEntry
    {
        std::string description;
        Command callback;
    };

    /**
     * @brief Handles normalize name for this object.
     * @param name Name of the item to find.
     * @return The normalize name value.
     */
    static std::string NormalizeName(std::string_view name);
    /**
     * @brief Handles tokenize for this object.
     * @param line The line value used by this operation.
     * @param arguments Text passed to the console command.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool Tokenize(std::string_view line, Arguments &arguments, std::string &error);

    struct StreamCapture;

    mutable std::mutex mutex_;
    std::map<std::string, CommandEntry> commands_;
    std::vector<BuildConsoleEntry> logEntries_;
    std::uint64_t logRevision_ = 0;
    std::size_t maximumLogLines_ = 4096;
    std::unique_ptr<StreamCapture> capture_;
};
