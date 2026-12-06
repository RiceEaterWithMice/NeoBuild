#include "BuildConsole.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <iostream>
#include <streambuf>
#include <thread>
#include <utility>

#if !defined(BUILD_CONSOLE_USE_STREAM_TEE) && (defined(_WIN32) || defined(__unix__) || defined(__APPLE__))
#define BUILD_CONSOLE_FD_CAPTURE 1
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#else
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#endif
#endif

#if defined(BUILD_CONSOLE_FD_CAPTURE)
static int DuplicateDescriptor(int descriptor)
{
#if defined(_WIN32)
    return ::_dup(descriptor);
#else
    return ::dup(descriptor);
#endif
}

static int RedirectDescriptor(int source, int destination)
{
#if defined(_WIN32)
    return ::_dup2(source, destination);
#else
    return ::dup2(source, destination);
#endif
}

static int CloseDescriptor(int descriptor)
{
#if defined(_WIN32)
    return ::_close(descriptor);
#else
    return ::close(descriptor);
#endif
}

static int CreateDescriptorPipe(int pipeEnds[2])
{
#if defined(_WIN32)
    return ::_pipe(pipeEnds, 4096, _O_BINARY | _O_NOINHERIT);
#else
    return ::pipe(pipeEnds);
#endif
}

static std::ptrdiff_t ReadDescriptor(int descriptor, char *buffer, std::size_t size)
{
#if defined(_WIN32)
    return ::_read(descriptor, buffer, static_cast<unsigned int>(size));
#else
    return ::read(descriptor, buffer, size);
#endif
}

static std::ptrdiff_t WriteDescriptor(int descriptor, const char *buffer, std::size_t size)
{
#if defined(_WIN32)
    return ::_write(descriptor, buffer, static_cast<unsigned int>(size));
#else
    return ::write(descriptor, buffer, size);
#endif
}

static int GetStreamDescriptor(std::FILE *stream)
{
#if defined(_WIN32)
    return ::_fileno(stream);
#else
    return ::fileno(stream);
#endif
}

static void SetDescriptorCloseOnExec(int descriptor)
{
#if !defined(_WIN32)
    ::fcntl(descriptor, F_SETFD, FD_CLOEXEC);
#else
    (void)descriptor;
#endif
}
#endif

// Splits written text into lines and hands each complete line to the console.
// The partial last line is kept until its newline arrives.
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
        saved_ = DuplicateDescriptor(descriptor_);
        if (saved_ < 0) return false;
        if (CreateDescriptorPipe(pipeEnds) != 0)
        {
            CloseDescriptor(saved_);
            saved_ = -1;
            return false;
        }
        SetDescriptorCloseOnExec(pipeEnds[0]);
        SetDescriptorCloseOnExec(pipeEnds[1]);
        if (RedirectDescriptor(pipeEnds[1], descriptor_) < 0)
        {
            CloseDescriptor(pipeEnds[0]);
            CloseDescriptor(pipeEnds[1]);
            CloseDescriptor(saved_);
            saved_ = -1;
            return false;
        }
        CloseDescriptor(pipeEnds[1]);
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
        RedirectDescriptor(saved_, descriptor_);
        stop_.store(true);
        if (thread_.joinable()) thread_.join();
        splitter_.Flush();
        CloseDescriptor(read_);
        CloseDescriptor(saved_);
        read_ = -1;
        saved_ = -1;
    }

private:
    void Pump()
    {
        char buffer[4096];
#if defined(_WIN32)
        const intptr_t pipeValue = ::_get_osfhandle(read_);
        if (pipeValue == -1) return;
        const HANDLE pipe = reinterpret_cast<HANDLE>(pipeValue);
        while (true)
        {
            DWORD available = 0;
            if (!::PeekNamedPipe(pipe, nullptr, 0, nullptr, &available, nullptr))
                break;

            if (available == 0)
            {
                if (stop_.load()) break;
                ::Sleep(1);
                continue;
            }

            const std::size_t bytesToRead = std::min<std::size_t>(available, sizeof(buffer));
            const std::ptrdiff_t count = ReadDescriptor(read_, buffer, bytesToRead);
            if (count <= 0) break;
            Forward(buffer, static_cast<std::size_t>(count));
            splitter_.Append(buffer, static_cast<std::size_t>(count));
        }
#else
        while (true)
        {
            pollfd entry{ read_, POLLIN, 0 };
            const int ready = ::poll(&entry, 1, 50);
            if (ready > 0)
            {
                const std::ptrdiff_t count = ReadDescriptor(read_, buffer, sizeof(buffer));
                if (count > 0)
                {
                    Forward(buffer, static_cast<std::size_t>(count));
                    splitter_.Append(buffer, static_cast<std::size_t>(count));
                    continue;
                }
                if (count == 0) break;
            } else if (ready == 0 && stop_.load())
            {
                break;
            }
        }
#endif
    }

    void Forward(const char *data, std::size_t size)
    {
        while (size > 0)
        {
            const std::ptrdiff_t written = WriteDescriptor(saved_, data, size);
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

BuildConsole::~BuildConsole()
{
    ReleaseStandardStreams();
}

void BuildConsole::Shutdown() noexcept
{
    ReleaseStandardStreams();
    {
        std::lock_guard<std::mutex> lock(mutex_);
        commands_.clear();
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
    capture->standardOutput = std::make_unique<BuildConsoleDescriptorCapture>(
        *this, GetStreamDescriptor(stdout), stdout, false);
    capture->standardError = std::make_unique<BuildConsoleDescriptorCapture>(
        *this, GetStreamDescriptor(stderr), stderr, true);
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
    capture_->standardError.reset();
    capture_->standardOutput.reset();
    capture_.reset();
}

bool BuildConsole::IsCapturingStandardStreams() const noexcept
{
    return capture_ != nullptr;
}

BuildConsoleSeverity BuildConsole::ClassifyText(std::string_view text, bool fromErrorStream)
{
    std::string lower(text);
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    const auto contains = [&lower](std::string_view needle) { return lower.find(needle) != std::string::npos; };

    if (contains("error") || contains("failed") || contains("fatal") || contains("could not") ||
        contains("cannot") || contains("can't") || contains("unable to") || contains("exception"))
        return BuildConsoleSeverity::Error;
    if (contains("warning") || contains("warn:") || contains("deprecated"))
        return BuildConsoleSeverity::Warning;
    return fromErrorStream ? BuildConsoleSeverity::Warning : BuildConsoleSeverity::Info;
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
    AddLog(BuildConsoleSeverity::Command, std::string("] ") + std::string(line));

    Arguments arguments;
    std::string error;
    if (!Tokenize(line, arguments, error))
    {
        AddLog(BuildConsoleSeverity::Error, "Error: " + error);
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
        AddLog(BuildConsoleSeverity::Error, "Unknown command: " + arguments.front());
        return false;
    }

    arguments.erase(arguments.begin());
    try
    {
        callback(arguments);
    }
    catch (const std::exception &exception)
    {
        AddLog(BuildConsoleSeverity::Error, std::string("Command failed: ") + exception.what());
        return false;
    }
    catch (...)
    {
        AddLog(BuildConsoleSeverity::Error, "Command failed with an unknown error");
        return false;
    }
    return true;
}

void BuildConsole::AddLog(std::string_view message)
{
    AddLog(ClassifyText(message), message);
}

void BuildConsole::AddLog(BuildConsoleSeverity severity, std::string_view message)
{
    std::lock_guard<std::mutex> lock(mutex_);
    logEntries_.push_back({ severity, std::string(message) });
    if (logEntries_.size() > maximumLogLines_)
        logEntries_.erase(logEntries_.begin(), logEntries_.begin() +
                          static_cast<std::ptrdiff_t>(logEntries_.size() - maximumLogLines_));
    ++logRevision_;
}

void BuildConsole::ClearLog()
{
    std::lock_guard<std::mutex> lock(mutex_);
    logEntries_.clear();
    ++logRevision_;
}

std::vector<std::string> BuildConsole::GetLogLines() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<std::string> lines;
    lines.reserve(logEntries_.size());
    for (const BuildConsoleEntry &entry : logEntries_) lines.push_back(entry.text);
    return lines;
}

std::vector<BuildConsoleEntry> BuildConsole::GetLogEntries() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return logEntries_;
}

std::uint64_t BuildConsole::GetLogRevision() const noexcept
{
    std::lock_guard<std::mutex> lock(mutex_);
    return logRevision_;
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
