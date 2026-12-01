#pragma once

#include <Core/BuildInputEvent.h>
#include <SDK/BuildGame.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class Duke3DReplaySystem final
{
public:
    enum class Mode : std::uint8_t
    {
        Idle,
        Recording,
        Playback
    };

    bool Initialize(const BuildGameImports &imports) noexcept;
    void Shutdown() noexcept;

    bool BeginRecording(const std::string &mapName);
    void RecordInput(const BuildInputEvent &event);
    bool EndRecording(const std::string &path, std::string *error = nullptr);

    bool BeginPlayback(const std::string &path, const std::string &expectedMap,
                       std::string *error = nullptr);
    std::vector<BuildInputEvent> ConsumeCurrentFrame();
    void AdvanceFrame() noexcept;
    void Stop() noexcept;

    Mode GetMode() const noexcept;
    std::uint64_t GetFrame() const noexcept;
    std::size_t GetEventCount() const noexcept;

private:
    struct Event
    {
        std::uint64_t frame = 0;
        BuildInputEvent input;
    };

    const BuildGameImports *imports_ = nullptr;
    std::vector<Event> events_;
    std::size_t playbackCursor_ = 0;
    std::uint64_t frame_ = 0;
    Mode mode_ = Mode::Idle;
    std::string mapName_;
};
