#include "BuildConsole.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <utility>


void BuildConsole::Shutdown() noexcept
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        commands_.clear();
        logLines_.clear();
    }
    BuildModule::Shutdown();
}

std::string BuildConsole::NormalizeName(std::string_view name)
{
    std::string result;
    result.reserve(name.size());
    for (const unsigned char character : name)
        result.push_back(static_cast<char>(std::tolower(character)));
    return result;
}

bool BuildConsole::Tokenize(std::string_view line, Arguments &arguments, std::string &error)
{
    arguments.clear();
    error.clear();

    std::string token;
    char quote = '\0';
    bool escaping = false;
    bool tokenStarted = false;

    for (const char character : line)
    {
        if (escaping)
        {
            token.push_back(character);
            escaping = false;
            tokenStarted = true;
            continue;
        }
        if (character == '\\')
        {
            escaping = true;
            tokenStarted = true;
            continue;
        }
        if (quote != '\0')
        {
            if (character == quote) quote = '\0';
            else token.push_back(character);
            tokenStarted = true;
            continue;
        }
        if (character == '\'' || character == '"')
        {
            quote = character;
            tokenStarted = true;
            continue;
        }
        if (std::isspace(static_cast<unsigned char>(character)) != 0)
        {
            if (tokenStarted)
            {
                arguments.push_back(std::move(token));
                token.clear();
                tokenStarted = false;
            }
            continue;
        }
        token.push_back(character);
        tokenStarted = true;
    }

    if (escaping)
    {
        error = "Command ends with an unfinished escape";
        return false;
    }
    if (quote != '\0')
    {
        error = "Command contains an unfinished quoted string";
        return false;
    }
    if (tokenStarted) arguments.push_back(std::move(token));
    return true;
}

bool BuildConsole::RegisterCommand(std::string name, std::string description, Command command)
{
    const std::string key = NormalizeName(name);
    if (key.empty() || !command || key.find_first_of(" \t\r\n") != std::string::npos)
        return false;

    std::lock_guard<std::mutex> lock(mutex_);
    return commands_.emplace(key, CommandEntry{ std::move(description), std::move(command) }).second;
}

bool BuildConsole::UnregisterCommand(std::string_view name)
{
    std::lock_guard<std::mutex> lock(mutex_);
    return commands_.erase(NormalizeName(name)) != 0;
}

bool BuildConsole::ExecuteLine(std::string_view line)
{
    if (line.empty()) return true;
    AddLog(std::string("] ") + std::string(line));

    Arguments arguments;
    std::string error;
    if (!Tokenize(line, arguments, error))
    {
        AddLog("Error: " + error);
        return false;
    }
    if (arguments.empty()) return true;

    Command callback;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto found = commands_.find(NormalizeName(arguments.front()));
        if (found == commands_.end())
        {
            // The message is added after releasing the lock.
        }
        else
        {
            callback = found->second.callback;
        }
    }

    if (!callback)
    {
        AddLog("Unknown command: " + arguments.front());
        return false;
    }

    arguments.erase(arguments.begin());
    try
    {
        callback(arguments);
    }
    catch (const std::exception &exception)
    {
        AddLog(std::string("Command failed: ") + exception.what());
        return false;
    }
    catch (...)
    {
        AddLog("Command failed with an unknown error");
        return false;
    }
    return true;
}

void BuildConsole::AddLog(std::string_view message)
{
    std::lock_guard<std::mutex> lock(mutex_);
    logLines_.emplace_back(message);
    if (logLines_.size() > maximumLogLines_)
        logLines_.erase(logLines_.begin(), logLines_.begin() +
                        static_cast<std::ptrdiff_t>(logLines_.size() - maximumLogLines_));
}

void BuildConsole::ClearLog()
{
    std::lock_guard<std::mutex> lock(mutex_);
    logLines_.clear();
}

std::vector<std::string> BuildConsole::GetLogLines() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return logLines_;
}

std::vector<BuildConsoleCommand> BuildConsole::GetCommands() const
{
    std::vector<BuildConsoleCommand> result;
    std::lock_guard<std::mutex> lock(mutex_);
    result.reserve(commands_.size());
    for (const auto &entry : commands_)
        result.push_back({ entry.first, entry.second.description });
    return result;
}
