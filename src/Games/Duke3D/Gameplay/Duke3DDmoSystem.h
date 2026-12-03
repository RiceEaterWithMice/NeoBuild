#pragma once

#include <SDK/BuildGame.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct Duke3DDmoHeader
{
    std::uint8_t version = 116;
    std::uint8_t volumeNumber = 0;
    std::uint8_t levelNumber = 0;
    std::uint8_t playerSkill = 1;
    std::uint8_t cooperative = 0;
    std::uint8_t friendlyFire = 0;
    std::uint16_t playerCount = 1;
    std::uint16_t monstersOff = 0;
    std::int32_t respawnMonsters = 0;
    std::int32_t respawnItems = 0;
    std::int32_t respawnInventory = 0;
    std::int32_t playerAi = 0;
    std::array<char, 16 * 32> playerNames{};
    std::int32_t autoRun = 0;
    std::string boardName;
    std::uint8_t aimMode = 0;
};

struct Duke3DDmoInput
{
    std::int8_t angle = 0;
    std::int8_t horizon = 0;
    std::int16_t forward = 0;
    std::int16_t sideways = 0;
    std::uint32_t bits = 0;
};

class Duke3DDmoSystem final
{
public:
    enum class Mode : std::uint8_t
    {
        Idle,
        Recording,
        Playback
    };

    static constexpr std::uint8_t SharewareVersion = 27;
    static constexpr std::uint8_t AtomicVersion = 116;
    static constexpr std::size_t RecordSize = 12;
    static constexpr std::size_t RecordsPerBatch = 2520;
    static constexpr std::size_t MaximumFrames = 1000000;
    static constexpr std::size_t MaximumFileSize = 64u * 1024u * 1024u;

    bool Initialize(const BuildGameImports &imports) noexcept;
    void Shutdown() noexcept;

    bool BeginRecording(const Duke3DDmoHeader &header, std::string *error = nullptr);
    bool RecordFrame(const Duke3DDmoInput &input);
    bool RecordTimeStep(double deltaSeconds, const Duke3DDmoInput &sample);
    bool AdvancePlaybackTime(double deltaSeconds, Duke3DDmoInput &input) noexcept;
    bool EndRecording(const std::string &path, std::string *error = nullptr);

    bool BeginPlayback(const std::string &path, std::string *error = nullptr);
    bool ConsumeFrame(Duke3DDmoInput &input) noexcept;
    void Stop() noexcept;

    Mode GetMode() const noexcept;
    const Duke3DDmoHeader &GetHeader() const noexcept;
    std::size_t GetFrameCount() const noexcept;
    std::size_t GetPlaybackPosition() const noexcept;
    std::string GetStartingMap() const;

    static bool MakeHeaderForMap(const std::string &mapName, std::uint8_t skill,
                                 Duke3DDmoHeader &header);
    static bool ValidateHeader(const Duke3DDmoHeader &header,
                               std::string *error = nullptr);

private:
    static void WriteInput(const Duke3DDmoInput &input,
                           std::vector<std::uint8_t> &bytes);
    static bool ReadInput(const std::uint8_t *bytes, std::size_t size,
                          Duke3DDmoInput &input) noexcept;

    const BuildGameImports *imports_ = nullptr;
    Duke3DDmoHeader header_;
    std::vector<Duke3DDmoInput> frames_;
    std::size_t playbackPosition_ = 0;
    double recordingTickTime_ = 0.0;
    double playbackTickTime_ = 0.0;
    double pendingAngle_ = 0.0;
    double pendingHorizon_ = 0.0;
    double pendingForward_ = 0.0;
    double pendingSideways_ = 0.0;
    std::uint32_t pendingBits_ = 0;
    Mode mode_ = Mode::Idle;
};
