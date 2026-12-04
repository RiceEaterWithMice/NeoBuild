/**
 * @file BuildDemoSystem.h
 * @brief Records and plays back game input demos.
 */
#pragma once

#include "../Core/BuildExport.h"
#include "../Core/BuildModule.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

/**
 * @brief Stores the build dmo header data used by this part of NeoBuild.
 */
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

/**
 * @brief Stores the build dmo input data used by this part of NeoBuild.
 */
struct BuildDmoInput
{
    std::int8_t angle = 0;
    std::int8_t horizon = 0;
    std::int16_t forward = 0;
    std::int16_t sideways = 0;
    std::uint32_t bits = 0;
};

/**
 * @brief Records and plays back game input demos.
 */
class BUILD_ENGINE_API BuildDemoSystem final : public BuildModule
{
public:
    /**
     * @brief Lists the values used for mode.
     */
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

    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept override;

    /**
     * @brief Starts recording.
     * @param header The header value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool BeginRecording(const BuildDmoHeader &header, std::string *error = nullptr);
    /**
     * @brief Handles record frame for this object.
     * @param input The input value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RecordFrame(const BuildDmoInput &input);
    /**
     * @brief Handles record time step for this object.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @param sample The sample value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RecordTimeStep(double deltaSeconds, const BuildDmoInput &sample);
    /**
     * @brief Handles advance playback time for this object.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @param input The input value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool AdvancePlaybackTime(double deltaSeconds, BuildDmoInput &input) noexcept;
    /**
     * @brief Finishes recording.
     * @param path File path used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool EndRecording(const std::string &path, std::string *error = nullptr);

    /**
     * @brief Starts playback.
     * @param path File path used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool BeginPlayback(const std::string &path, std::string *error = nullptr);
    /**
     * @brief Handles consume frame for this object.
     * @param input The input value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ConsumeFrame(BuildDmoInput &input) noexcept;
    /**
     * @brief Stops the current operation and clears its active state.
     */
    void Stop() noexcept;

    /**
     * @brief Returns the current mode.
     * @return The mode value.
     */
    Mode GetMode() const noexcept;
    /**
     * @brief Returns the current header.
     * @return Reference to the current header.
     */
    const BuildDmoHeader &GetHeader() const noexcept;
    /**
     * @brief Returns the current frame count.
     * @return The frame count value.
     */
    std::size_t GetFrameCount() const noexcept;
    /**
     * @brief Returns the current playback position.
     * @return The playback position value.
     */
    std::size_t GetPlaybackPosition() const noexcept;
    /**
     * @brief Returns the current starting map.
     * @return The starting map value.
     */
    std::string GetStartingMap() const;

    /**
     * @brief Handles make header for map for this object.
     * @param mapName The map name value used by this operation.
     * @param skill The skill value used by this operation.
     * @param header The header value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool MakeHeaderForMap(const std::string &mapName, std::uint8_t skill,
                                 BuildDmoHeader &header);
    /**
     * @brief Handles validate header for this object.
     * @param header The header value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool ValidateHeader(const BuildDmoHeader &header,
                               std::string *error = nullptr);

private:
    /**
     * @brief Handles write input for this object.
     * @param input The input value used by this operation.
     * @param bytes The bytes value used by this operation.
     */
    static void WriteInput(const BuildDmoInput &input,
                           std::vector<std::uint8_t> &bytes);
    /**
     * @brief Handles read input for this object.
     * @param bytes The bytes value used by this operation.
     * @param size The size value used by this operation.
     * @param input The input value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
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
