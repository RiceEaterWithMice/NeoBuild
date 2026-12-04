/**
 * @file Duke3DGameFlow.cpp
 * @brief Tracks the active game state and handles pause, death, respawn and level transition timing.
 */
#include "Duke3DGameFlow.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr double DeathDelay = 2.0;
}

void Duke3DGameFlow::Reset() noexcept
{
    state_ = State::Playing;
    deathTime_ = 0.0;
    respawnRequested_ = false;
}

bool Duke3DGameFlow::TogglePause() noexcept
{
    if (state_ == State::Playing)
    {

        Pause();
        return true;
    }
    if (state_ == State::Paused)
    {

        Resume();
        return true;
    }
    return false;
}

void Duke3DGameFlow::Pause() noexcept
{
    if (state_ == State::Playing) state_ = State::Paused;
}

void Duke3DGameFlow::Resume() noexcept
{
    if (state_ == State::Paused) state_ = State::Playing;
}

void Duke3DGameFlow::FixedUpdate(double deltaSeconds, std::int32_t playerHealth,
                                 std::int32_t lives) noexcept
{
    if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0) return;
    const double step = std::min(deltaSeconds, 0.25);

    if (state_ == State::Playing)
    {
        if (playerHealth <= 0)
        {
            state_ = State::Dying;
            deathTime_ = 0.0;
        }
        return;
    }

    if (state_ != State::Dying) return;
    deathTime_ += step;
    if (deathTime_ < DeathDelay) return;

    if (lives > 1)
    {
        respawnRequested_ = true;
    } else
    {
        state_ = State::GameOver;
    }
}

bool Duke3DGameFlow::ConsumeRespawnRequest() noexcept
{
    if (!respawnRequested_) return false;
    respawnRequested_ = false;
    return true;
}

void Duke3DGameFlow::CompleteRespawn() noexcept
{
    deathTime_ = 0.0;
    respawnRequested_ = false;
    state_ = State::Playing;
}

Duke3DGameFlow::State Duke3DGameFlow::GetState() const noexcept
{
    return state_;
}

double Duke3DGameFlow::GetDeathTime() const noexcept
{
    return deathTime_;
}
