/**
 * @file KenBuildPlayerController.cpp
 * @brief Handles player input and movement in KenBuild.
 */
#include "KenBuildPlayerController.h"

#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>
#include <Geometry/BuildSpriteSystem.h>
#include <Systems/BuildInputSystem.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

static constexpr double KenBuildPi = 3.1415926535897932384626433832795;
static constexpr double KenBuildTimerRate = 280.0;
static constexpr double KenBuildTicksPerFrame = 3.0;
static constexpr double KenBuildTickSeconds = KenBuildTicksPerFrame / KenBuildTimerRate;
static constexpr double KenBuildEyeHeight = 32.0 * 256.0;
static constexpr double KenBuildClipDistance = 128.0;
static constexpr double KenBuildClipClearance = 4.0 * 256.0;
static constexpr std::uint32_t KenBuildClipMask = 0x00010001u;

bool KenBuildPlayerController::Initialize(const BuildGameImports &imports,
                                          std::int32_t playerSprite)
{
    if (!imports.world || !imports.geometry || !imports.sprites || !imports.input ||
        /**
         * @brief Handles get for this part of the project.
         * @return The get value.
         */
        playerSprite < 0 || !imports.sprites->Get(static_cast<std::size_t>(playerSprite)))
        return false;

    imports_ = &imports;
    playerSprite_ = playerSprite;
    tickAccumulator_ = 0.0;
    hasPreviousCamera_ = false;
    verticalVelocity_ = 0.0;
    forwardVelocity_ = 0;
    strafeVelocity_ = 0;
    angularVelocity_ = 0;
    health_ = 100;
    deaths_ = 0;
    bombs_ = 0;
    missiles_ = 0;
    grabbers_ = 0;
    flyUntilLockClock_ = 0;
    return true;
}

void KenBuildPlayerController::Shutdown() noexcept
{
    imports_ = nullptr;
    playerSprite_ = -1;
    tickAccumulator_ = 0.0;
    hasPreviousCamera_ = false;
    verticalVelocity_ = 0.0;
    forwardVelocity_ = 0;
    strafeVelocity_ = 0;
    angularVelocity_ = 0;
    flyUntilLockClock_ = 0;
}

bool KenBuildPlayerController::IsDown(BuildKey key) const noexcept
{
    return imports_ && imports_->input && imports_->input->IsKeyDown(key);
}

bool KenBuildPlayerController::IsFlying() const noexcept
{
    return imports_ && imports_->world &&
        flyUntilLockClock_ > imports_->world->tickNumber * 3u;
}

void KenBuildPlayerController::FixedUpdate(double deltaSeconds)
{
    if (!imports_ || !imports_->world || !imports_->geometry || !imports_->input ||
        /**
         * @brief Handles isfinite for this part of the project.
         * @param deltaSeconds Elapsed time in seconds for this update.
         * @return The isfinite value.
         */
        !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0)
        return;

    tickAccumulator_ = std::min(tickAccumulator_ + deltaSeconds, 0.25);
    while (tickAccumulator_ >= KenBuildTickSeconds)
    {
        /**
         * @brief Handles run ken build tick for this part of the project.
         * @return The run ken build tick value.
         */
        RunKenBuildTick();
        tickAccumulator_ -= KenBuildTickSeconds;
        ++imports_->world->tickNumber;
    }
}

void KenBuildPlayerController::RunKenBuildTick()
{
    previousCamera_ = imports_->world->camera;
    hasPreviousCamera_ = true;
    /**
     * @brief Updates input velocity using the elapsed time.
     * @return The update input velocity value.
     */
    UpdateInputVelocity();
    /**
     * @brief Updates movement using the elapsed time.
     * @return The update movement value.
     */
    UpdateMovement();
    /**
     * @brief Updates vertical position using the elapsed time.
     * @return The update vertical position value.
     */
    UpdateVerticalPosition();
    /**
     * @brief Handles synchronize player sprite for this part of the project.
     * @return The synchronize player sprite value.
     */
    SynchronizePlayerSprite();
}

BuildCamera KenBuildPlayerController::GetInterpolatedCamera(double extraSeconds) const noexcept
{
    if (!imports_ || !imports_->world) return {};
    const BuildCamera &current = imports_->world->camera;
    if (!hasPreviousCamera_ || previousCamera_.sector != current.sector) return current;

    // Teleports and other scripted moves change the camera outside the tick; show them at once.
    constexpr double SnapDistance = 2048.0;
    constexpr std::int32_t SnapAngle = 128;
    const double dx = current.position.x - previousCamera_.position.x;
    const double dy = current.position.y - previousCamera_.position.y;
    const double dz = current.position.z - previousCamera_.position.z;
    std::int32_t angleDelta = (current.angle - previousCamera_.angle) & 2047;
    if (angleDelta > 1024) angleDelta -= 2048;
    if (std::hypot(dx, dy) > SnapDistance || std::abs(dz) > SnapDistance * 4.0 ||
        std::abs(angleDelta) > SnapAngle)
        return current;

    const double alpha = std::clamp((tickAccumulator_ + std::max(0.0, extraSeconds)) /
                                    KenBuildTickSeconds, 0.0, 1.0);
    BuildCamera blended = current;
    blended.position.x = previousCamera_.position.x + dx * alpha;
    blended.position.y = previousCamera_.position.y + dy * alpha;
    blended.position.z = previousCamera_.position.z + dz * alpha;
    blended.angle = (previousCamera_.angle + static_cast<std::int32_t>(std::lround(angleDelta * alpha))) & 2047;
    blended.horizon = previousCamera_.horizon +
        static_cast<std::int32_t>(std::lround((current.horizon - previousCamera_.horizon) * alpha));
    return blended;
}

void KenBuildPlayerController::UpdateInputVelocity()
{
    const bool strafeModifier = IsDown(BuildKey::RightControl);

    if (!strafeModifier)
    {
        if (IsDown(BuildKey::Left)) angularVelocity_ = std::max(angularVelocity_ - 16 * 3, -128);
        if (IsDown(BuildKey::Right)) angularVelocity_ = std::min(angularVelocity_ + 16 * 3, 127);
    } else
    {
        if (IsDown(BuildKey::Left)) strafeVelocity_ = std::min(strafeVelocity_ + 8 * 3, 127);
        if (IsDown(BuildKey::Right)) strafeVelocity_ = std::max(strafeVelocity_ - 8 * 3, -128);
    }

    if (IsDown(BuildKey::Up)) forwardVelocity_ = std::min(forwardVelocity_ + 8 * 3, 127);
    if (IsDown(BuildKey::Down)) forwardVelocity_ = std::max(forwardVelocity_ - 8 * 3, -128);
    if (IsDown(BuildKey::Comma)) strafeVelocity_ = std::min(strafeVelocity_ + 8 * 3, 127);
    if (IsDown(BuildKey::Period)) strafeVelocity_ = std::max(strafeVelocity_ - 8 * 3, -128);

    if (angularVelocity_ < 0) angularVelocity_ = std::min(angularVelocity_ + 12 * 3, 0);
    if (angularVelocity_ > 0) angularVelocity_ = std::max(angularVelocity_ - 12 * 3, 0);
    if (strafeVelocity_ < 0) strafeVelocity_ = std::min(strafeVelocity_ + 2 * 3, 0);
    if (strafeVelocity_ > 0) strafeVelocity_ = std::max(strafeVelocity_ - 2 * 3, 0);
    if (forwardVelocity_ < 0) forwardVelocity_ = std::min(forwardVelocity_ + 2 * 3, 0);
    if (forwardVelocity_ > 0) forwardVelocity_ = std::max(forwardVelocity_ - 2 * 3, 0);
}

void KenBuildPlayerController::UpdateMovement()
{
    BuildWorld &world = *imports_->world;
    BuildCamera &camera = world.camera;
    const bool running = IsDown(BuildKey::LeftShift) || IsDown(BuildKey::RightShift);
    const std::int32_t movementTicks = running ? 6 : 3;

    const std::int32_t angle = camera.angle & 2047;
    const std::int32_t forwardAngle = (angle + 512) & 2047;
    const std::int32_t strafeAngle = (angle + 1536) & 2047;
    const std::int32_t sineForwardX = world.sineTable[static_cast<std::size_t>(forwardAngle)];
    const std::int32_t sineForwardY = world.sineTable[static_cast<std::size_t>(angle)];
    const std::int32_t sineStrafeX = world.sineTable[static_cast<std::size_t>(angle)];
    const std::int32_t sineStrafeY = world.sineTable[static_cast<std::size_t>(strafeAngle)];

    std::int64_t xVector = 0;
    std::int64_t yVector = 0;
    if (forwardVelocity_ != 0)
    {
        xVector += (static_cast<std::int64_t>(forwardVelocity_) * movementTicks * sineForwardX) >> 3;
        yVector += (static_cast<std::int64_t>(forwardVelocity_) * movementTicks * sineForwardY) >> 3;
    }
    if (strafeVelocity_ != 0)
    {
        xVector += (static_cast<std::int64_t>(strafeVelocity_) * movementTicks * sineStrafeX) >> 3;
        yVector += (static_cast<std::int64_t>(strafeVelocity_) * movementTicks * sineStrafeY) >> 3;
    }

    // BUILD clipmove treats the vectors as 16.14 fixed-point values. Convert
    // those values to world-space displacement for BuildGeometry.
    if (IsFlying())
    {
        xVector *= 2;
        yVector *= 2;
    }
    constexpr double FixedVectorScale = 1.0 / 16384.0;
    const BuildMoveResult moved = imports_->geometry->ClipMove(
        camera.position, camera.sector,
        { static_cast<double>(xVector) * FixedVectorScale,
          static_cast<double>(yVector) * FixedVectorScale },
        KenBuildClipDistance, KenBuildClipClearance, KenBuildClipClearance,
        KenBuildClipMask);
    camera.position = moved.position;
    camera.sector = moved.sector;

    const BuildMoveResult pushed = imports_->geometry->PushMove(
        camera.position, camera.sector, KenBuildClipDistance,
        KenBuildClipClearance, KenBuildClipClearance, KenBuildClipMask);
    camera.position = pushed.position;
    camera.sector = pushed.sector;

    const std::int32_t turnTicks = running ? 4 : 3;
    if (angularVelocity_ != 0)
        camera.angle = (camera.angle + ((angularVelocity_ * turnTicks) >> 4)) & 2047;

    if (IsDown(BuildKey::PageDown)) camera.horizon = std::min(camera.horizon + 4, 200);
    if (IsDown(BuildKey::PageUp)) camera.horizon = std::max(camera.horizon - 4, 0);
}

void KenBuildPlayerController::UpdateVerticalPosition()
{
    BuildWorld &world = *imports_->world;
    BuildCamera &camera = world.camera;
    if (camera.sector < 0 || static_cast<std::size_t>(camera.sector) >= world.sectors.size())
        return;

    const BuildVerticalRange range = imports_->geometry->GetZRange(
        camera.position, camera.sector, KenBuildClipDistance, KenBuildClipMask);
    const bool running = IsDown(BuildKey::LeftShift) || IsDown(BuildKey::RightShift);

    if (IsFlying())
    {
        if (IsDown(BuildKey::A))
        {
            verticalVelocity_ -= 192.0;
            if (running) verticalVelocity_ -= 192.0;
        }
        if (IsDown(BuildKey::Z))
        {
            verticalVelocity_ += 192.0;
            if (running) verticalVelocity_ += 192.0;
        }
        verticalVelocity_ -= verticalVelocity_ / 4.0;
        if (verticalVelocity_ > 0.0) verticalVelocity_ = std::max(0.0, verticalVelocity_ - 1.0);
        /**
         * @brief Handles if for this part of the project.
         * @return The if value.
         */
        else if (verticalVelocity_ < 0.0) verticalVelocity_ = std::min(0.0, verticalVelocity_ + 1.0);
        camera.position.z += verticalVelocity_;
    } else
    {
        double goalZ = range.floorZ - KenBuildEyeHeight;
        const BuildSector &sector = world.sectors[static_cast<std::size_t>(camera.sector)];
        if (sector.lotag == 4)
            goalZ = range.floorZ - (8.0 * 256.0);

        if (goalZ < range.ceilingZ + (16.0 * 256.0))
            goalZ = (range.floorZ + range.ceilingZ) * 0.5;

        if (IsDown(BuildKey::A) && camera.position.z >= range.floorZ - KenBuildEyeHeight)
        {
            goalZ -= 16.0 * 256.0;
            if (running) goalZ -= 24.0 * 256.0;
        }
        if (IsDown(BuildKey::Z))
        {
            goalZ += 12.0 * 256.0;
            if (running) goalZ += 12.0 * 256.0;
        }

        if (camera.position.z < goalZ)
            verticalVelocity_ += 3.0 * 16.0;
        else
            verticalVelocity_ = ((goalZ - camera.position.z) * 3.0) / 32.0;

        camera.position.z += verticalVelocity_;
    }

    const double floorLimit = range.floorZ - (4.0 * 256.0);
    const double ceilingLimit = range.ceilingZ + (4.0 * 256.0);
    if (camera.position.z > floorLimit)
    {
        camera.position.z = floorLimit;
        verticalVelocity_ = 0.0;
    }
    if (camera.position.z < ceilingLimit)
    {
        camera.position.z = ceilingLimit;
        verticalVelocity_ = 0.0;
    }
}

void KenBuildPlayerController::SynchronizePlayerSprite()
{
    BuildCamera &camera = imports_->world->camera;
    BuildSprite *player = imports_->sprites->Get(static_cast<std::size_t>(playerSprite_));
    if (!player) return;
    player->position = camera.position;
    player->position.z += KenBuildEyeHeight;
    player->sector = static_cast<std::int16_t>(camera.sector);
    player->angle = static_cast<std::int16_t>(camera.angle & 2047);
}

std::int32_t KenBuildPlayerController::GetPlayerSprite() const noexcept { return playerSprite_; }
std::int32_t KenBuildPlayerController::GetHealth() const noexcept { return health_; }
std::int32_t KenBuildPlayerController::GetDeaths() const noexcept { return deaths_; }
std::int32_t KenBuildPlayerController::GetBombs() const noexcept { return bombs_; }
std::int32_t KenBuildPlayerController::GetMissiles() const noexcept { return missiles_; }
std::int32_t KenBuildPlayerController::GetGrabbers() const noexcept { return grabbers_; }

std::int32_t KenBuildPlayerController::GetFlightTimeSeconds() const noexcept
{
    if (!imports_ || !imports_->world) return 0;
    const std::uint64_t lockClock = imports_->world->tickNumber * 3u;
    if (flyUntilLockClock_ <= lockClock) return 0;
    return static_cast<std::int32_t>(std::min<std::uint64_t>(
        1000u, (flyUntilLockClock_ - lockClock + 119u) / 120u));
}

void KenBuildPlayerController::AddBombs(std::int32_t amount) noexcept
{
    if (amount > 0) bombs_ = std::min(999, bombs_ + amount);
}

void KenBuildPlayerController::AddMissiles(std::int32_t amount) noexcept
{
    if (amount > 0) missiles_ = std::min(999, missiles_ + amount);
}

void KenBuildPlayerController::AddGrabbers(std::int32_t amount) noexcept
{
    if (amount > 0) grabbers_ = std::min(999, grabbers_ + amount);
}

void KenBuildPlayerController::AddFlightTime(std::int32_t lockTicks) noexcept
{
    if (!imports_ || !imports_->world || lockTicks <= 0) return;
    const std::uint64_t lockClock = imports_->world->tickNumber * 3u;
    flyUntilLockClock_ = std::max(flyUntilLockClock_, lockClock) +
        static_cast<std::uint64_t>(lockTicks);
}

void KenBuildPlayerController::Damage(std::int32_t amount) noexcept
{
    if (amount <= 0 || health_ <= 0) return;
    health_ = std::max(0, health_ - amount);
    if (health_ == 0) ++deaths_;
}

void KenBuildPlayerController::Heal(std::int32_t amount) noexcept
{
    if (amount > 0 && health_ > 0) health_ = std::min(999, health_ + amount);
}
