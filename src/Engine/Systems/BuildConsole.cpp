/**
 * @file BuildConsole.cpp
 * @brief Stores console commands and log messages and runs commands entered by the user.
 */
#include "BuildConsole.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <exception>
#include <iostream>
#include <streambuf>
#include <thread>
#include <utility>

#if (defined(__unix__) || defined(__APPLE__)) && !defined(BUILD_CONSOLE_USE_STREAM_TEE)
#define BUILD_CONSOLE_FD_CAPTURE 1
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#endif

// Splits written text into lines and hands each complete line to the console.
// The partial last line is kept until its newline arrives.
/**
 * @brief Stores or manages the build console line splitter data used by this part of the project.
 */
class BuildConsoleLineSplitter
{
public:
    BuildConsoleLineSplitter(BuildConsole &console, bool errorStream)
        : console_(console), errorStream_(errorStream) {}

    void Append(const char *data, std::size_t size)
    {
        for (std::size_t i = 0; i < size; ++i)
        {
            const char c = data[i];
            if (c == '\n') Emit();
            else if (c != '\r') pending_.push_back(c);
            // A runaway line without a newline is cut so memory stays bounded.
            if (pending_.size() >= MaximumLineBytes) Emit();
        }
    }

    void Flush()
    {
        if (!pending_.empty()) Emit();
    }

private:
    static constexpr std::size_t MaximumLineBytes = 2048;

    void Emit()
    {
        console_.AddLog(BuildConsole::ClassifyText(pending_, errorStream_), pending_);
        pending_.clear();
    }

    BuildConsole &console_;
    bool errorStream_;
    std::string pending_;
};

#if defined(BUILD_CONSOLE_FD_CAPTURE)
// Redirects a file descriptor into a pipe and forwards everything read from it
// both to the console and to the descriptor's original destination.
/**
 * @brief Stores or manages the build console descriptor capture data used by this part of the project.
 */
class BuildConsoleDescriptorCapture
{
public:
    BuildConsoleDescriptorCapture(BuildConsole &console, int descriptor, std::FILE *stream, bool errorStream)
        : descriptor_(descriptor), stream_(stream), splitter_(console, errorStream) {}

    ~BuildConsoleDescriptorCapture() { Stop(); }

    bool Start()
    {
        int pipeEnds[2] = { -1, -1 };
        std::fflush(stream_);
        saved_ = ::dup(descriptor_);
        if (saved_ < 0) return false;
        if (::pipe(pipeEnds) != 0)
        {
            ::close(saved_);
            saved_ = -1;
            return false;
        }
        ::fcntl(pipeEnds[0], F_SETFD, FD_CLOEXEC);
        ::fcntl(pipeEnds[1], F_SETFD, FD_CLOEXEC);
        if (::dup2(pipeEnds[1], descriptor_) < 0)
        {
            ::close(pipeEnds[0]);
            ::close(pipeEnds[1]);
            ::close(saved_);
            saved_ = -1;
            return false;
        }
        ::close(pipeEnds[1]);
        read_ = pipeEnds[0];
        // stdout becomes a pipe and would turn fully buffered, which delays
        // lines in the console; keep it line buffered.
        if (stream_ == stdout) std::setvbuf(stdout, nullptr, _IOLBF, 0);
        thread_ = std::thread([this] { Pump(); });
        return true;
    }

    void Stop() noexcept
    {
        if (saved_ < 0) return;
        std::fflush(stream_);
        // Restoring the descriptor closes the last writer of the pipe.
        ::dup2(saved_, descriptor_);
        stop_.store(true);
        if (thread_.joinable()) thread_.join();
        splitter_.Flush();
        ::close(read_);
        ::close(saved_);
        read_ = -1;
        saved_ = -1;
    }

private:
    void Pump()
    {
        char buffer[4096];
        while (true)
        {
            pollfd entry{ read_, POLLIN, 0 };
            const int ready = ::poll(&entry, 1, 50);
            if (ready > 0)
            {
                const ssize_t count = ::read(read_, buffer, sizeof(buffer));
                if (count > 0)
                {
                    Forward(buffer, static_cast<std::size_t>(count));
                    splitter_.Append(buffer, static_cast<std::size_t>(count));
                    continue;
                }
                if (count == 0) break;
            }
            else if (ready == 0 && stop_.load())
            {
                break;
            }
        }
    }

    void Forward(const char *data, std::size_t size)
    {
        while (size > 0)
        {
            const ssize_t written = ::write(saved_, data, size);
            if (written <= 0) return;
            data += written;
            size -= static_cast<std::size_t>(written);
        }
    }

    int descriptor_;
    std::FILE *stream_;
    int saved_ = -1;
    int read_ = -1;
    std::atomic<bool> stop_{ false };
    std::thread thread_;
    BuildConsoleLineSplitter splitter_;
};
#endif

// Replaces the buffer of a C++ stream so text written to it is also logged.
/**
 * @brief Stores or manages the build console stream tee data used by this part of the project.
 */
class BuildConsoleStreamTee final : public std::streambuf
{
public:
    BuildConsoleStreamTee(BuildConsole &console, std::ostream &stream, bool errorStream)
        : stream_(stream), original_(stream.rdbuf()), splitter_(console, errorStream)
    {
        stream_.rdbuf(this);
    }

    ~BuildConsoleStreamTee() override
    {
        stream_.rdbuf(original_);
        splitter_.Flush();
    }

protected:
    int_type overflow(int_type character) override
    {
        if (traits_type::eq_int_type(character, traits_type::eof())) return traits_type::not_eof(character);
        const char c = traits_type::to_char_type(character);
        std::lock_guard<std::mutex> lock(mutex_);
        splitter_.Append(&c, 1);
        return original_->sputc(c) == traits_type::eof() ? traits_type::eof() : character;
    }

    std::streamsize xsputn(const char *data, std::streamsize count) override
    {
        if (count <= 0) return 0;
        std::lock_guard<std::mutex> lock(mutex_);
        splitter_.Append(data, static_cast<std::size_t>(count));
        return original_->sputn(data, count);
    }

    int sync() override { return original_->pubsync(); }

private:
    std::ostream &stream_;
    std::streambuf *original_;
    std::mutex mutex_;
    BuildConsoleLineSplitter splitter_;
};

/**
 * @brief Stores or manages the build console data used by this part of the project.
 */
struct BuildConsole::StreamCapture
{
#if defined(BUILD_CONSOLE_FD_CAPTURE)
    std::unique_ptr<BuildConsoleDescriptorCapture> standardOutput;
    std::unique_ptr<BuildConsoleDescriptorCapture> standardError;
#else
    std::unique_ptr<BuildConsoleStreamTee> standardOutput;
    std::unique_ptr<BuildConsoleStreamTee> standardError;
#endif
};

BuildConsole::BuildConsole() = default;

/**
 * @brief Handles ~build console for this part of NeoBuild.
 * @return The ~build console value.
 */
BuildConsole::~BuildConsole()
{
    /**
     * @brief Handles release standard streams for this part of NeoBuild.
     * @return The release standard streams value.
     */
    ReleaseStandardStreams();
}

void BuildConsole::Shutdown() noexcept
{
    /**
     * @brief Handles release standard streams for this part of NeoBuild.
     * @return The release standard streams value.
     */
    ReleaseStandardStreams();
    {
        /**
         * @brief Handles lock for this part of NeoBuild.
         * @param mutex_ The mutex_ value used by this operation.
         * @return The lock value.
         */
        std::lock_guard<std::mutex> lock(mutex_);
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        commands_.clear();
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        logEntries_.clear();
        ++logRevision_;
    }
    BuildModule::Shutdown();
}

bool BuildConsole::CaptureStandardStreams()
{
    if (capture_) return true;
    auto capture = std::make_unique<StreamCapture>();
#if defined(BUILD_CONSOLE_FD_CAPTURE)
    capture->standardOutput = std::make_unique<BuildConsoleDescriptorCapture>(*this, STDOUT_FILENO, stdout, false);
    capture->standardError = std::make_unique<BuildConsoleDescriptorCapture>(*this, STDERR_FILENO, stderr, true);
    if (!capture->standardOutput->Start() || !capture->standardError->Start()) return false;
#else
    capture->standardOutput = std::make_unique<BuildConsoleStreamTee>(*this, std::cout, false);
    capture->standardError = std::make_unique<BuildConsoleStreamTee>(*this, std::cerr, true);
#endif
    capture_ = std::move(capture);
    return true;
}

void BuildConsole::ReleaseStandardStreams() noexcept
{
    if (!capture_) return;
    // Streams are restored in reverse order of capture.
    /**
     * @brief Handles reset for this part of NeoBuild.
     * @return The reset value.
     */
    capture_->standardError.reset();
    /**
     * @brief Handles reset for this part of NeoBuild.
     * @return The reset value.
     */
    capture_->standardOutput.reset();
    /**
     * @brief Handles reset for this part of NeoBuild.
     * @return The reset value.
     */
    capture_.reset();
}

bool BuildConsole::IsCapturingStandardStreams() const noexcept
{
    return capture_ != nullptr;
}

BuildConsoleSeverity BuildConsole::ClassifyText(std::string_view text, bool fromErrorStream)
{
    /**
     * @brief Handles lower for this part of NeoBuild.
     * @param text The text value used by this operation.
     * @return The lower value.
     */
    std::string lower(text);
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const auto contains = [&lower](std::string_view needle) { return lower.find(needle) != std::string::npos; };

    if (contains("error") || contains("failed") || contains("fatal") || contains("could not") ||
        /**
         * @brief Handles contains for this part of NeoBuild.
         * @return The contains value.
         */
        contains("cannot") || contains("can't") || contains("unable to") || contains("exception"))
        return BuildConsoleSeverity::Error;
    if (contains("warning") || contains("warn:") || contains("deprecated"))
        return BuildConsoleSeverity::Warning;
    return fromErrorStream ? BuildConsoleSeverity::Warning : BuildConsoleSeverity::Info;
}

std::string BuildConsole::NormalizeName(std::string_view name)
{
    std::string result;
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @return The reserve value.
     */
    result.reserve(name.size());
    for (const unsigned char character : name)
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        result.push_back(static_cast<char>(std::tolower(character)));
    return result;
}

bool BuildConsole::Tokenize(std::string_view line, Arguments &arguments, std::string &error)
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    arguments.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    error.clear();

    std::string token;
    char quote = '\0';
    bool escaping = false;
    bool tokenStarted = false;

    for (const char character : line)
    {
        if (escaping)
        {
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param character The character value used by this operation.
             * @return The push_back value.
             */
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
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param character The character value used by this operation.
             * @return The push_back value.
             */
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
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @return The push_back value.
                 */
                arguments.push_back(std::move(token));
                /**
                 * @brief Handles clear for this part of NeoBuild.
                 * @return The clear value.
                 */
                token.clear();
                tokenStarted = false;
            }
            continue;
        }
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param character The character value used by this operation.
         * @return The push_back value.
         */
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

    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return commands_.emplace(key, CommandEntry{ std::move(description), std::move(command) }).second;
}

bool BuildConsole::UnregisterCommand(std::string_view name)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return commands_.erase(NormalizeName(name)) != 0;
}

bool BuildConsole::ExecuteLine(std::string_view line)
{
    if (line.empty()) return true;
    /**
     * @brief Handles add log for this part of NeoBuild.
     * @param Command The command value used by this operation.
     * @return The add log value.
     */
    AddLog(BuildConsoleSeverity::Command, std::string("] ") + std::string(line));

    Arguments arguments;
    std::string error;
    if (!Tokenize(line, arguments, error))
    {
        /**
         * @brief Handles add log for this part of NeoBuild.
         * @param Error The error value used by this operation.
         * @param error Receives a readable explanation if the operation fails.
         * @return The add log value.
         */
        AddLog(BuildConsoleSeverity::Error, "Error: " + error);
        return false;
    }
    if (arguments.empty()) return true;

    Command callback;
    {
        /**
         * @brief Handles lock for this part of NeoBuild.
         * @param mutex_ The mutex_ value used by this operation.
         * @return The lock value.
         */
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
        /**
         * @brief Handles add log for this part of NeoBuild.
         * @param Error The error value used by this operation.
         * @return The add log value.
         */
        AddLog(BuildConsoleSeverity::Error, "Unknown command: " + arguments.front());
        return false;
    }

    /**
     * @brief Handles erase for this part of NeoBuild.
     * @return The erase value.
     */
    arguments.erase(arguments.begin());
    try
    {
        /**
         * @brief Handles callback for this part of NeoBuild.
         * @param arguments Text passed to the console command.
         * @return The callback value.
         */
        callback(arguments);
    }
    catch (const std::exception &exception)
    {
        /**
         * @brief Handles add log for this part of NeoBuild.
         * @param Error The error value used by this operation.
         * @return The add log value.
         */
        AddLog(BuildConsoleSeverity::Error, std::string("Command failed: ") + exception.what());
        return false;
    }
    catch (...)
    {
        /**
         * @brief Handles add log for this part of NeoBuild.
         * @param Error The error value used by this operation.
         * @return The add log value.
         */
        AddLog(BuildConsoleSeverity::Error, "Command failed with an unknown error");
        return false;
    }
    return true;
}

void BuildConsole::AddLog(std::string_view message)
{
    /**
     * @brief Handles add log for this part of NeoBuild.
     * @param message Message to show or log.
     * @return The add log value.
     */
    AddLog(ClassifyText(message), message);
}

void BuildConsole::AddLog(BuildConsoleSeverity severity, std::string_view message)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    logEntries_.push_back({ severity, std::string(message) });
    if (logEntries_.size() > maximumLogLines_)
        /**
         * @brief Handles erase for this part of NeoBuild.
         * @return The erase value.
         */
        logEntries_.erase(logEntries_.begin(), logEntries_.begin() +
                          static_cast<std::ptrdiff_t>(logEntries_.size() - maximumLogLines_));
    ++logRevision_;
}

void BuildConsole::ClearLog()
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    logEntries_.clear();
    ++logRevision_;
}

std::vector<std::string> BuildConsole::GetLogLines() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> lines;
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @return The reserve value.
     */
    lines.reserve(logEntries_.size());
    for (const BuildConsoleEntry &entry : logEntries_) lines.push_back(entry.text);
    return lines;
}

std::vector<BuildConsoleEntry> BuildConsole::GetLogEntries() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return logEntries_;
}

std::uint64_t BuildConsole::GetLogRevision() const noexcept
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return logRevision_;
}

std::vector<BuildConsoleCommand> BuildConsole::GetCommands() const
{
    std::vector<BuildConsoleCommand> result;
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    /**
     * @brief Handles reserve for this part of NeoBuild.
     * @return The reserve value.
     */
    result.reserve(commands_.size());
    for (const auto &entry : commands_)
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        result.push_back({ entry.first, entry.second.description });
    return result;
}
