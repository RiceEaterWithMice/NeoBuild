#pragma once

#include <cstdint>

class Duke3DGameFlow final
{
public:
    enum class State : std::uint8_t
    {
        Playing,
        Paused,
        Dying,
        GameOver
    };

    void Reset() noexcept;
    bool TogglePause() noexcept;
    void Pause() noexcept;
    void Resume() noexcept;
    void FixedUpdate(double deltaSeconds, std::int32_t playerHealth,
                     std::int32_t lives) noexcept;
    bool ConsumeRespawnRequest() noexcept;
    void CompleteRespawn() noexcept;
    State GetState() const noexcept;
    double GetDeathTime() const noexcept;

private:
    State state_ = State::Playing;
    double deathTime_ = 0.0;
    bool respawnRequested_ = false;
};
