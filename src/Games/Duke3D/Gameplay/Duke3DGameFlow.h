/**
 * @file Duke3DGameFlow.h
 * @brief Tracks menu and gameplay state while moving between screens and levels.
 */
#pragma once

#include <cstdint>

/**
 * @brief Tracks menu and gameplay state while moving between screens and levels.
 */
class Duke3DGameFlow final
{
public:
    /**
     * @brief Lists the values used for state.
     */
    enum class State : std::uint8_t
    {
        Playing,
        Paused,
        Dying,
        GameOver
    };

    /**
     * @brief Restores this object to its starting state.
     */
    void Reset() noexcept;
    /**
     * @brief Handles toggle pause for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool TogglePause() noexcept;
    /**
     * @brief Handles pause for this object.
     */
    void Pause() noexcept;
    /**
     * @brief Handles resume for this object.
     */
    void Resume() noexcept;
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param deltaSeconds Elapsed time in seconds for this update.
     * @param playerHealth The player health value used by this operation.
     * @param lives The lives value used by this operation.
     */
    void FixedUpdate(double deltaSeconds, std::int32_t playerHealth,
                     std::int32_t lives) noexcept;
    /**
     * @brief Handles consume respawn request for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ConsumeRespawnRequest() noexcept;
    /**
     * @brief Handles complete respawn for this object.
     */
    void CompleteRespawn() noexcept;
    /**
     * @brief Returns the current state.
     * @return The state value.
     */
    State GetState() const noexcept;
    /**
     * @brief Returns the current death time.
     * @return The death time value.
     */
    double GetDeathTime() const noexcept;

private:
    State state_ = State::Playing;
    double deathTime_ = 0.0;
    bool respawnRequested_ = false;
};
