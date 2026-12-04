/**
 * @file KenBuildPlayerController.h
 * @brief Handles player input and movement in KenBuild.
 */
#pragma once

#include <SDK/BuildGame.h>

#include <cstdint>

/**
 * @brief Handles player input and movement in KenBuild.
 */
class KenBuildPlayerController final
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports The imports used by this operation.
     * @param playerSprite The player sprite used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports, std::int32_t playerSprite);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param deltaSeconds The delta seconds used by this operation.
     */
    void FixedUpdate(double deltaSeconds);
    // Camera blended between the last two gameplay ticks. extraSeconds is simulated time the
    // host has not yet fed to FixedUpdate (the fixed-step remainder).
    /**
     * @brief Returns the current interpolated camera.
     * @param extraSeconds The extra seconds used by this operation.
     * @return The interpolated camera value.
     */
    BuildCamera GetInterpolatedCamera(double extraSeconds) const noexcept;

    /**
     * @brief Returns the current player sprite.
     * @return The player sprite value.
     */
    std::int32_t GetPlayerSprite() const noexcept;
    /**
     * @brief Returns the current health.
     * @return The health value.
     */
    std::int32_t GetHealth() const noexcept;
    /**
     * @brief Returns the current deaths.
     * @return The deaths value.
     */
    std::int32_t GetDeaths() const noexcept;
    /**
     * @brief Returns the current bombs.
     * @return The bombs value.
     */
    std::int32_t GetBombs() const noexcept;
    /**
     * @brief Returns the current missiles.
     * @return The missiles value.
     */
    std::int32_t GetMissiles() const noexcept;
    /**
     * @brief Returns the current grabbers.
     * @return The grabbers value.
     */
    std::int32_t GetGrabbers() const noexcept;
    /**
     * @brief Returns the current flight time seconds.
     * @return The flight time seconds value.
     */
    std::int32_t GetFlightTimeSeconds() const noexcept;
    /**
     * @brief Handles add bombs for this object.
     * @param amount The amount used by this operation.
     */
    void AddBombs(std::int32_t amount) noexcept;
    /**
     * @brief Handles add missiles for this object.
     * @param amount The amount used by this operation.
     */
    void AddMissiles(std::int32_t amount) noexcept;
    /**
     * @brief Handles add grabbers for this object.
     * @param amount The amount used by this operation.
     */
    void AddGrabbers(std::int32_t amount) noexcept;
    /**
     * @brief Handles add flight time for this object.
     * @param lockTicks The lock ticks used by this operation.
     */
    void AddFlightTime(std::int32_t lockTicks) noexcept;
    /**
     * @brief Handles damage for this object.
     * @param amount The amount used by this operation.
     */
    void Damage(std::int32_t amount) noexcept;
    /**
     * @brief Handles heal for this object.
     * @param amount The amount used by this operation.
     */
    void Heal(std::int32_t amount) noexcept;

private:
    /**
     * @brief Handles run ken build tick for this object.
     */
    void RunKenBuildTick();
    /**
     * @brief Updates input velocity using the elapsed time.
     */
    void UpdateInputVelocity();
    /**
     * @brief Updates movement using the elapsed time.
     */
    void UpdateMovement();
    /**
     * @brief Updates vertical position using the elapsed time.
     */
    void UpdateVerticalPosition();
    /**
     * @brief Handles synchronize player sprite for this object.
     */
    void SynchronizePlayerSprite();
    /**
     * @brief Checks whether down is true.
     * @param key The key used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    bool IsDown(BuildKey key) const noexcept;
    /**
     * @brief Checks whether flying is true.
     * @return true when the condition is met; otherwise false.
     */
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
