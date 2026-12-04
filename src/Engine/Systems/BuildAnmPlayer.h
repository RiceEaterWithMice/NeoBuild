/**
 * @file BuildAnmPlayer.h
 * @brief Plays ANM frames and keeps track of animation timing.
 */
#pragma once

#include "../Core/BuildExport.h"
#include "../Core/BuildModule.h"
#include "../Resources/BuildAnmAnimation.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Owns the complete load, decode, clock and indexed-image presentation path
// for an ANM cinematic. Games retain control of their own audio cues and flow.
/**
 * @brief Plays ANM frames and keeps track of animation timing.
 */
class BUILD_ENGINE_API BuildAnmPlayer final : public BuildModule
{
public:
    /**
     * @brief Lists the values used for state.
     */
    enum class State : std::uint8_t
    {
        Stopped,
        Playing,
        Finished,
        Skipped,
        Failed
    };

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
     * @brief Handles play resource for this object.
     * @param resourceName The resource name value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool PlayResource(const std::string &resourceName, std::string *error = nullptr);
    /**
     * @brief Updates this object's state using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void Update(double deltaSeconds);
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Render();
    /**
     * @brief Handles skip for this object.
     */
    void Skip() noexcept;
    /**
     * @brief Stops the current operation and clears its active state.
     */
    void Stop() noexcept;

    /**
     * @brief Returns the current state.
     * @return The state value.
     */
    State GetState() const noexcept;
    /**
     * @brief Checks whether playing is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsPlaying() const noexcept;
    /**
     * @brief Returns the current current frame.
     * @return The current frame value.
     */
    std::size_t GetCurrentFrame() const noexcept;
    /**
     * @brief Returns the current playback frame count.
     * @return The playback frame count value.
     */
    std::size_t GetPlaybackFrameCount() const noexcept;
    /**
     * @brief Returns the current record count.
     * @return The record count value.
     */
    std::size_t GetRecordCount() const noexcept;
    /**
     * @brief Returns the current frames per second.
     * @return The frames per second value.
     */
    std::uint16_t GetFramesPerSecond() const noexcept;
    /**
     * @brief Returns the current palette.
     * @return Reference to the current palette.
     */
    const std::array<std::uint8_t, 768> &GetPalette() const noexcept;
    /**
     * @brief Returns the current error.
     * @return Reference to the current error.
     */
    const std::string &GetError() const noexcept;

private:
    /**
     * @brief Handles fail for this object.
     * @param message Message to send or display.
     */
    void Fail(const std::string &message);

    BuildAnmAnimation animation_;
    std::vector<std::uint8_t> framePixels_;
    std::string resourceName_;
    std::string error_;
    double elapsedSeconds_ = 0.0;
    std::size_t currentFrame_ = 0;
    State state_ = State::Stopped;
};
