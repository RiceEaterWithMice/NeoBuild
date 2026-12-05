#pragma once

#include "../Core/BuildExport.h"
#include "../Core/BuildModule.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct BuildDmoHeader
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

struct BuildDmoInput
{
    std::int8_t angle = 0;
    std::int8_t horizon = 0;
    std::int16_t forward = 0;
    std::int16_t sideways = 0;
    std::uint32_t bits = 0;
};

class BUILD_ENGINE_API BuildDemoSystem final : public BuildModule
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
    // The 1.0/1.1 shareware demos have no version byte. A header with this
    // value was read from that layout and can only be played, not recorded.
    static constexpr std::uint8_t LegacyVersion = 0;
    static constexpr std::size_t LegacyRecordSize = 10;
    static constexpr std::size_t RecordSize = 12;
    static constexpr std::size_t RecordsPerBatch = 2520;
    static constexpr std::size_t MaximumFrames = 1000000;
    static constexpr std::size_t MaximumFileSize = 64u * 1024u * 1024u;

    bool Initialize(const BuildEngineImports &imports) override;
    void Shutdown() noexcept override;

    bool BeginRecording(const BuildDmoHeader &header, std::string *error = nullptr);
    bool RecordFrame(const BuildDmoInput &input);
    bool RecordTimeStep(double deltaSeconds, const BuildDmoInput &sample);
    bool AdvancePlaybackTime(double deltaSeconds, BuildDmoInput &input) noexcept;
    // Appends every whole tic that falls due within deltaSeconds, so a caller
    // can run one simulation step per recorded tic. Returns false when no
    // playback is active. Playback ends once the last tic has been handed out.
    bool TakePlaybackTics(double deltaSeconds, std::vector<BuildDmoInput> &tics);
    // Recorded input rate of the loaded or recording stream.
    double GetTicsPerSecond() const noexcept;
    bool EndRecording(const std::string &path, std::string *error = nullptr);

    bool BeginPlayback(const std::string &path, std::string *error = nullptr);
    bool ConsumeFrame(BuildDmoInput &input) noexcept;
    void Stop() noexcept;

    Mode GetMode() const noexcept;
    const BuildDmoHeader &GetHeader() const noexcept;
    std::size_t GetFrameCount() const noexcept;
    std::size_t GetPlaybackPosition() const noexcept;
    std::string GetStartingMap() const;

    static bool MakeHeaderForMap(const std::string &mapName, std::uint8_t skill,
                                 BuildDmoHeader &header);
    static bool ValidateHeader(const BuildDmoHeader &header,
                               std::string *error = nullptr);

private:
    static void WriteInput(const BuildDmoInput &input,
                           std::vector<std::uint8_t> &bytes);
    static bool ReadInput(const std::uint8_t *bytes, std::size_t size,
                          BuildDmoInput &input) noexcept;

    BuildDmoHeader header_;
    std::vector<BuildDmoInput> frames_;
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
