#pragma once

#include <SDK/BuildGame.h>

#include <cstdint>

class KenBuildPlayerController final
{
public:
    bool Initialize(const BuildGameImports &imports, std::int32_t playerSprite);
    void Shutdown() noexcept;
    void FixedUpdate(double deltaSeconds);
    // Camera blended between the last two gameplay ticks. extraSeconds is simulated time the
    // host has not yet fed to FixedUpdate (the fixed-step remainder).
    BuildCamera GetInterpolatedCamera(double extraSeconds) const noexcept;

    std::int32_t GetPlayerSprite() const noexcept;
    std::int32_t GetHealth() const noexcept;
    std::int32_t GetDeaths() const noexcept;
    std::int32_t GetBombs() const noexcept;
    std::int32_t GetMissiles() const noexcept;
    std::int32_t GetGrabbers() const noexcept;
    std::int32_t GetFlightTimeSeconds() const noexcept;
    void AddBombs(std::int32_t amount) noexcept;
    void AddMissiles(std::int32_t amount) noexcept;
    void AddGrabbers(std::int32_t amount) noexcept;
    void AddFlightTime(std::int32_t lockTicks) noexcept;
    void Damage(std::int32_t amount) noexcept;
    void Heal(std::int32_t amount) noexcept;

private:
    void RunKenBuildTick();
    void UpdateInputVelocity();
    void UpdateMovement();
    void UpdateVerticalPosition();
    void SynchronizePlayerSprite();
    bool IsDown(BuildKey key) const noexcept;
    bool IsFlying() const noexcept;

    const BuildGameImports *imports_ = nullptr;
    std::int32_t playerSprite_ = -1;
    double tickAccumulator_ = 0.0;
    BuildCamera previousCamera_;
    bool hasPreviousCamera_ = false;
    double verticalVelocity_ = 0.0;
    std::int32_t forwardVelocity_ = 0;
    std::int32_t strafeVelocity_ = 0;
    std::int32_t angularVelocity_ = 0;
    std::int32_t health_ = 100;
    std::int32_t deaths_ = 0;
    std::int32_t bombs_ = 0;
    std::int32_t missiles_ = 0;
    std::int32_t grabbers_ = 0;
    std::uint64_t flyUntilLockClock_ = 0;
};
