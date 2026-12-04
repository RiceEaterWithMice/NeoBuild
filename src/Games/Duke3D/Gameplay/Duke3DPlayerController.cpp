/**
 * @file Duke3DPlayerController.cpp
 * @brief Handles player input, movement, damage and inventory actions.
 */
#include "Duke3DPlayerController.h"
#include "Duke3DActorSystem.h"
#include "Duke3DTraversalSystem.h"

#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>
#include <Geometry/BuildSpriteSystem.h>

#include <algorithm>
#include <cmath>

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
constexpr double FullTurn = 6.28318530717958647692;
constexpr double AngleUnitsPerTurn = 2048.0;
constexpr double PlayerEyeHeight = 38.0 * 256.0;
constexpr double PlayerClipRadius = 164.0;
constexpr double PlayerZRangeDistance = 163.0;
constexpr double VerticalClearance = 4.0 * 256.0;
constexpr double PlayerFloorClearance = 20.0 * 256.0;
constexpr double ShallowWaterFloorClearance = 4.0 * 256.0;
constexpr double Gravity = 4200.0;
constexpr std::int64_t PlayerGroundOffset = 40 * 256;
constexpr std::int64_t PlayerShallowWaterGroundOffset = 34 * 256;
constexpr std::int64_t PlayerGravityPerTic = 80;
constexpr std::int64_t PlayerMaximumFallSpeed = 4096 + 2048;
constexpr std::int64_t PlayerHardLandingMinimumSpeed = 6144 >> 1;
constexpr std::int64_t PlayerMinimumJumpClearance = 56 * 256;
constexpr std::int32_t PlayerMaximumJumpCounter = 1024 + 256;
constexpr std::int32_t PlayerJumpCounterStep = 180;
constexpr std::uint32_t PlayerClipMask = 0x00010001u;
constexpr std::int16_t PlayerSpriteStatus = 10;
constexpr double PlayerPhysicsTicSeconds = 1.0 / 30.0;
constexpr std::int32_t PlayerWalkingInput = 40;
constexpr std::int32_t PlayerRunningInput = 80;
constexpr std::int32_t PlayerMaximumMovementInput = 90;
constexpr std::int64_t PlayerMovementTicScale = 4 * 64;
constexpr unsigned int PlayerFrictionShift = 16;
constexpr std::int64_t PlayerBaseFriction = 53200;
constexpr std::int64_t PlayerCrouchFriction = 0x2000;
constexpr std::int64_t PlayerWaterFriction = 0x1400;
constexpr std::int64_t PlayerMinimumVelocity = 2048;
constexpr double PlayerVelocityPositionScale = 16384.0;
}

/**
 * @brief Handles shift right arithmetic for this part of Duke3D.
 * @param value Value to set or check.
 * @param shift The shift value used by this operation.
 * @return The shift right arithmetic value.
 */
static std::int64_t ShiftRightArithmetic(std::int64_t value, unsigned int shift) noexcept
{
    const std::int64_t divisor = std::int64_t{ 1 } << shift;
    if (value >= 0) return value / divisor;
    return -(((-value) + divisor - 1) / divisor);
}

/**
 * @brief Applies player friction to the current object or world.
 * @param velocity The velocity value used by this operation.
 * @param friction The friction value used by this operation.
 * @return The apply player friction value.
 */
static std::int64_t ApplyPlayerFriction(std::int64_t velocity,
                                        std::int64_t friction) noexcept
{
    const std::int64_t product = velocity * friction;
    return ShiftRightArithmetic(product, PlayerFrictionShift);
}

bool Duke3DPlayerController::Initialize(const BuildGameImports &imports)
{
    if (!imports.world || !imports.geometry || !imports.sprites || !imports.view)
        return false;

    imports_ = &imports;
    /**
     * @brief Handles fill for this part of Duke3D.
     * @param false The false value used by this operation.
     * @return The fill value.
     */
    keysDown_.fill(false);
    verticalSpeed_ = 0.0;
    verticalVelocity_ = 0;
    horizontalVelocityX_ = 0;
    horizontalVelocityY_ = 0;
    movementTicAccumulator_ = 0.0;
    jumpingToggle_ = false;
    jumpingCounter_ = 0;
    fallingCounter_ = 0;
    hardLandingCounter_ = 0;
    mouseDeltaX_ = 0;
    mouseDeltaY_ = 0;
    jumpRequested_ = false;
    grounded_ = false;
    underwater_ = false;
    onLadder_ = false;
    traversalSpeedScale_ = 1.0;
    gravityScale_ = 1.0;
    ladderClimbSpeed_ = 0.0;
    selectedInventoryItem_ = Duke3DInventoryItem::Medkit;
    actors_ = nullptr;

    BuildWorld &world = *imports.world;
    if (world.camera.sector < 0 ||
        static_cast<std::size_t>(world.camera.sector) >= world.sectors.size())
        return false;

    spawnPosition_ = world.camera.position;
    spawnSector_ = world.camera.sector;
    spawnAngle_ = world.camera.angle;

    BuildSprite player;
    player.position = world.camera.position;
    player.position.z += PlayerEyeHeight;
    player.sector = static_cast<std::int16_t>(world.camera.sector);
    player.status = PlayerSpriteStatus;
    player.texture = -1;
    player.clipDistance = static_cast<std::uint8_t>(PlayerClipRadius);
    player.owner = -1;

    playerSprite_ = imports.sprites->Create(player);
    if (playerSprite_ < 0)
    {
        imports_ = nullptr;
        return false;
    }

    return true;
}

void Duke3DPlayerController::Shutdown() noexcept
{
    if (imports_ && playerSprite_ >= 0 && imports_->sprites)
        /**
         * @brief Handles destroy for this part of Duke3D.
         * @return The destroy value.
         */
        imports_->sprites->Destroy(static_cast<std::size_t>(playerSprite_));

    imports_ = nullptr;
    actors_ = nullptr;
    playerSprite_ = -1;
    /**
     * @brief Handles fill for this part of Duke3D.
     * @param false The false value used by this operation.
     * @return The fill value.
     */
    keysDown_.fill(false);
    mouseDeltaX_ = 0;
    mouseDeltaY_ = 0;
    jumpRequested_ = false;
    grounded_ = false;
    underwater_ = false;
    onLadder_ = false;
    traversalSpeedScale_ = 1.0;
    gravityScale_ = 1.0;
    ladderClimbSpeed_ = 0.0;
    damageFlashRemaining_ = 0.0;
    lastDamageType_ = Duke3DDamageType::Generic;
    verticalSpeed_ = 0.0;
    verticalVelocity_ = 0;
    horizontalVelocityX_ = 0;
    horizontalVelocityY_ = 0;
    movementTicAccumulator_ = 0.0;
    jumpingToggle_ = false;
    jumpingCounter_ = 0;
    fallingCounter_ = 0;
    hardLandingCounter_ = 0;
    selectedInventoryItem_ = Duke3DInventoryItem::Medkit;
    alwaysRun_ = false;
    invertMouse_ = false;
    mouseSensitivity_ = 2.0;
    screenTilting_ = 1;
    spawnSector_ = -1;
    spawnPosition_ = {};
    spawnAngle_ = 0;
}

void Duke3DPlayerController::SetMovementOptions(bool alwaysRun, double mouseSensitivity,
                                                bool invertMouse,
                                                std::uint8_t screenTilting) noexcept
{
    alwaysRun_ = alwaysRun;
    mouseSensitivity_ = std::clamp(mouseSensitivity, 0.1, 10.0);
    invertMouse_ = invertMouse;
    screenTilting_ = std::min<std::uint8_t>(screenTilting, 2);
}

void Duke3DPlayerController::SetTraversalProfile(const Duke3DTraversalProfile &profile) noexcept
{
    underwater_ = profile.underwater;
    onLadder_ = profile.onLadder;
    traversalSpeedScale_ = std::clamp(profile.horizontalScale, 0.1, 1.0);
    gravityScale_ = std::clamp(profile.gravityScale, 0.0, 1.0);
    ladderClimbSpeed_ = std::clamp(profile.climbSpeed, 0.0, 10000.0);
}

void Duke3DPlayerController::SetActorSystem(const Duke3DActorSystem *actors) noexcept
{
    actors_ = actors;
}

void Duke3DPlayerController::ClearInputState() noexcept
{
    /**
     * @brief Handles fill for this part of Duke3D.
     * @param false The false value used by this operation.
     * @return The fill value.
     */
    keysDown_.fill(false);
    mouseDeltaX_ = 0;
    mouseDeltaY_ = 0;
    jumpRequested_ = false;
}

bool Duke3DPlayerController::Respawn() noexcept
{
    if (spawnSector_ < 0 || !TeleportTo(spawnPosition_, spawnSector_, spawnAngle_))
        return false;

    if (imports_ && imports_->sprites && playerSprite_ >= 0)
    {
        BuildSprite *player = imports_->sprites->Get(
            static_cast<std::size_t>(playerSprite_));
        if (player) player->flags = static_cast<std::uint16_t>(player->flags & ~0x8000u);
    }

    /**
     * @brief Handles fill for this part of Duke3D.
     * @param false The false value used by this operation.
     * @return The fill value.
     */
    keysDown_.fill(false);
    mouseDeltaX_ = 0;
    mouseDeltaY_ = 0;
    jumpRequested_ = false;
    verticalSpeed_ = 0.0;
    verticalVelocity_ = 0;
    horizontalVelocityX_ = 0;
    horizontalVelocityY_ = 0;
    movementTicAccumulator_ = 0.0;
    jumpingToggle_ = false;
    jumpingCounter_ = 0;
    fallingCounter_ = 0;
    hardLandingCounter_ = 0;
    grounded_ = false;
    damageFlashRemaining_ = 0.0;
    lastDamageType_ = Duke3DDamageType::Generic;
    selectedInventoryItem_ = Duke3DInventoryItem::Medkit;
    /**
     * @brief Handles prepare respawn for this part of Duke3D.
     * @return The prepare respawn value.
     */
    state_.PrepareRespawn();
    return true;
}

void Duke3DPlayerController::HandleInput(const BuildInputEvent &event) noexcept
{
    if (!imports_) return;
    if (event.type == BuildInputEventType::FocusLost)
    {
        /**
         * @brief Clears the keys and buttons currently held by the player.
         * @return The clear input state value.
         */
        ClearInputState();
        return;
    }
    if (state_.GetHealth() <= 0)
    {
        /**
         * @brief Clears the keys and buttons currently held by the player.
         * @return The clear input state value.
         */
        ClearInputState();
        return;
    }

    if (event.type == BuildInputEventType::KeyDown ||
        event.type == BuildInputEventType::KeyUp)
    {
        const std::size_t index = static_cast<std::size_t>(event.key);
        if (index < keysDown_.size())
            keysDown_[index] = event.type == BuildInputEventType::KeyDown;

        if (event.type == BuildInputEventType::KeyDown && !event.repeat)
        {
            if (event.key == BuildKey::Space)
                jumpRequested_ = true;
            /**
             * @brief Handles if for this part of Duke3D.
             * @param key Input key used by this operation.
             * @return The if value.
             */
            else if (event.key == BuildKey::B)
                /**
                 * @brief Handles cycle inventory item for this part of Duke3D.
                 * @return The cycle inventory item value.
                 */
                CycleInventoryItem();
            /**
             * @brief Handles if for this part of Duke3D.
             * @param key Input key used by this operation.
             * @return The if value.
             */
            else if (event.key == BuildKey::V)
                /**
                 * @brief Handles use selected inventory item for this part of Duke3D.
                 * @return The use selected inventory item value.
                 */
                UseSelectedInventoryItem();
        }
    /**
     * @brief Handles if for this part of Duke3D.
     * @param type Damage or event type to apply.
     * @return The if value.
     */
    } else if (event.type == BuildInputEventType::MouseMoved)
    {
        mouseDeltaX_ += event.deltaX;
        mouseDeltaY_ += event.deltaY;
    }
}

void Duke3DPlayerController::FixedUpdate(double deltaSeconds)
{
    if (!imports_ || !imports_->world || !imports_->geometry) return;

    const double step = std::clamp(deltaSeconds, 0.0, 0.1);
    if (step <= 0.0) return;

    if (state_.GetHealth() <= 0)
    {
        /**
         * @brief Clears the keys and buttons currently held by the player.
         * @return The clear input state value.
         */
        ClearInputState();
        horizontalVelocityX_ = 0;
        horizontalVelocityY_ = 0;
        verticalVelocity_ = 0;
        verticalSpeed_ = 0.0;
        movementTicAccumulator_ = 0.0;
        hardLandingCounter_ = 0;
        /**
         * @brief Updates player sprite using the elapsed time.
         * @return The update player sprite value.
         */
        UpdatePlayerSprite();
        /**
         * @brief Sets the camera to the value supplied by the caller.
         * @param camera Camera state to read or update.
         * @return The set camera value.
         */
        imports_->view->SetCamera(imports_->world->camera);
        return;
    }

    /**
     * @brief Updates timed effects using the elapsed time.
     * @param step The step value used by this operation.
     * @param false The false value used by this operation.
     * @return The update timed effects value.
     */
    state_.UpdateTimedEffects(step, false);
    damageFlashRemaining_ = std::max(0.0, damageFlashRemaining_ - step);
    /**
     * @brief Updates look using the elapsed time.
     * @param step The step value used by this operation.
     * @return The update look value.
     */
    UpdateLook(step);

    movementTicAccumulator_ += step;
    while (movementTicAccumulator_ + 1.0e-9 >= PlayerPhysicsTicSeconds)
    {
        // Duke3D resolves floor/ceiling contact before applying horizontal thrust.
        /**
         * @brief Updates vertical movement using the elapsed time.
         * @param PlayerPhysicsTicSeconds The player physics tic seconds value used by this operation.
         * @return The update vertical movement value.
         */
        UpdateVerticalMovement(PlayerPhysicsTicSeconds);
        if (state_.GetHealth() <= 0)
        {
            horizontalVelocityX_ = 0;
            horizontalVelocityY_ = 0;
            movementTicAccumulator_ = 0.0;
            break;
        }
        /**
         * @brief Updates horizontal movement using the elapsed time.
         * @param PlayerPhysicsTicSeconds The player physics tic seconds value used by this operation.
         * @return The update horizontal movement value.
         */
        UpdateHorizontalMovement(PlayerPhysicsTicSeconds);
        movementTicAccumulator_ -= PlayerPhysicsTicSeconds;
    }
    /**
     * @brief Updates player sprite using the elapsed time.
     * @return The update player sprite value.
     */
    UpdatePlayerSprite();

    /**
     * @brief Sets the camera to the value supplied by the caller.
     * @param camera Camera state to read or update.
     * @return The set camera value.
     */
    imports_->view->SetCamera(imports_->world->camera);
}

std::uint32_t Duke3DPlayerController::GetDmoActionBits(bool firing) const noexcept
{
    std::uint32_t bits = 0;
    if (state_.GetHealth() <= 0) return bits;
    if (IsDown(BuildKey::Space)) bits |= 1u << 0;
    if (IsDown(BuildKey::LeftControl) || IsDown(BuildKey::RightControl)) bits |= 1u << 1;
    if (firing) bits |= 1u << 2;
    if (IsDown(BuildKey::PageUp)) bits |= 1u << 3;
    if (IsDown(BuildKey::PageDown)) bits |= 1u << 4;
    if (IsDown(BuildKey::I)) bits |= 1u << 13;
    if (IsDown(BuildKey::O)) bits |= 1u << 14;
    if (IsDown(BuildKey::LeftShift) || IsDown(BuildKey::RightShift) || alwaysRun_)
        bits |= 1u << 5;
    if (IsDown(BuildKey::Left)) bits |= 1u << 6;
    if (IsDown(BuildKey::Right)) bits |= 1u << 7;

    std::uint32_t weaponSelection = 0;
    for (unsigned int index = 1; index <= 9; ++index)
    {
        const BuildKey key = static_cast<BuildKey>(
            static_cast<unsigned int>(BuildKey::Digit0) + index);
        if (IsDown(key))
            weaponSelection = index;
    }
    if (IsDown(BuildKey::Digit0)) weaponSelection = 10;
    bits |= (weaponSelection & 0x0fu) << 8;

    if (IsDown(BuildKey::Home)) bits |= 1u << 18;
    if (IsDown(BuildKey::H)) bits |= 1u << 19;
    if (IsDown(BuildKey::B)) bits |= 1u << 20;
    if (IsDown(BuildKey::K)) bits |= 1u << 22;
    if (IsDown(BuildKey::J)) bits |= 1u << 25;
    if (IsDown(BuildKey::N)) bits |= 1u << 27;
    if (IsDown(BuildKey::Backspace)) bits |= 1u << 28;
    if (IsDown(BuildKey::E)) bits |= 1u << 29;
    if (IsDown(BuildKey::V)) bits |= 1u << 30;
    if (IsDown(BuildKey::Escape)) bits |= 1u << 31;
    return bits;
}

void Duke3DPlayerController::ApplyDmoInput(const BuildDmoInput &input,
                                           double deltaSeconds)
{
    if (!imports_ || !imports_->world || !imports_->geometry || !imports_->view)
        return;
    if (state_.GetHealth() <= 0)
    {
        /**
         * @brief Clears the keys and buttons currently held by the player.
         * @return The clear input state value.
         */
        ClearInputState();
        return;
    }

    const double step = std::clamp(deltaSeconds, 0.0, 0.1);
    if (step <= 0.0) return;
    constexpr double DmoTicsPerSecond = 26.0;
    const double ticScale = step * DmoTicsPerSecond;

    const bool jumpDown = (input.bits & (1u << 0)) != 0;
    const bool wasJumpDown = IsDown(BuildKey::Space);
    keysDown_[static_cast<std::size_t>(BuildKey::Space)] = jumpDown;
    keysDown_[static_cast<std::size_t>(BuildKey::LeftControl)] =
        (input.bits & (1u << 1)) != 0;
    keysDown_[static_cast<std::size_t>(BuildKey::LeftShift)] =
        (input.bits & (1u << 5)) != 0;
    keysDown_[static_cast<std::size_t>(BuildKey::PageUp)] =
        (input.bits & ((1u << 3) | (1u << 13))) != 0;
    keysDown_[static_cast<std::size_t>(BuildKey::PageDown)] =
        (input.bits & ((1u << 4) | (1u << 14))) != 0;
    jumpRequested_ = jumpDown && !wasJumpDown;

    BuildCamera &camera = imports_->world->camera;
    camera.angle = (camera.angle + static_cast<std::int32_t>(
        std::lround(static_cast<double>(input.angle) * ticScale))) & 2047;
    camera.horizon = std::clamp(camera.horizon + static_cast<std::int32_t>(
        std::lround(static_cast<double>(input.horizon) * ticScale)), 20, 180);

    if (camera.sector >= 0 &&
        static_cast<std::size_t>(camera.sector) < imports_->world->sectors.size())
    {
        const BuildMoveResult moved = imports_->geometry->ClipMove(
            camera.position, camera.sector,
            { static_cast<double>(input.forward) * ticScale,
              static_cast<double>(input.sideways) * ticScale },
            PlayerClipRadius, VerticalClearance, PlayerFloorClearance, PlayerClipMask);
        camera.position = moved.position;
        camera.sector = moved.sector;
        const BuildMoveResult pushed = imports_->geometry->PushMove(
            camera.position, camera.sector, PlayerClipRadius,
            VerticalClearance, VerticalClearance, PlayerClipMask);
        camera.position = pushed.position;
        camera.sector = pushed.sector;
    }

    /**
     * @brief Updates timed effects using the elapsed time.
     * @param step The step value used by this operation.
     * @return The update timed effects value.
     */
    state_.UpdateTimedEffects(step);
    damageFlashRemaining_ = std::max(0.0, damageFlashRemaining_ - step);
    /**
     * @brief Updates vertical movement using the elapsed time.
     * @param step The step value used by this operation.
     * @return The update vertical movement value.
     */
    UpdateVerticalMovement(step);
    /**
     * @brief Updates player sprite using the elapsed time.
     * @return The update player sprite value.
     */
    UpdatePlayerSprite();
    /**
     * @brief Sets the camera to the value supplied by the caller.
     * @param camera Camera state to read or update.
     * @return The set camera value.
     */
    imports_->view->SetCamera(camera);
}

/**
 * @brief Returns the current game state.
 * @return The get state value.
 */
const Duke3DPlayerState &Duke3DPlayerController::GetState() const noexcept
{
    return state_;
}

/**
 * @brief Returns the current mutable state.
 * @return The get mutable state value.
 */
Duke3DPlayerState &Duke3DPlayerController::GetMutableState() noexcept
{
    return state_;
}

bool Duke3DPlayerController::IsGrounded() const noexcept
{
    return grounded_;
}

std::uint8_t Duke3DPlayerController::GetHardLandingCounter() const noexcept
{
    return hardLandingCounter_;
}

std::uint8_t Duke3DPlayerController::GetFallingCounter() const noexcept
{
    return static_cast<std::uint8_t>(std::clamp(fallingCounter_, 0, 255));
}

void Duke3DPlayerController::Damage(std::int32_t amount, Duke3DDamageType type) noexcept
{
    if (amount <= 0 || state_.GetHealth() <= 0) return;
    double armorRatio = 0.5;
    switch (type)
    {
    case Duke3DDamageType::Explosion: armorRatio = 0.25; break;
    case Duke3DDamageType::Fire: armorRatio = 0.1; break;
    case Duke3DDamageType::Electric: armorRatio = 0.2; break;
    case Duke3DDamageType::Drowning:
    case Duke3DDamageType::Fall: armorRatio = 0.0; break;
    case Duke3DDamageType::Generic:
    case Duke3DDamageType::Melee:
    case Duke3DDamageType::Projectile:
    default: armorRatio = 0.5; break;
    }
    if (type == Duke3DDamageType::Fire && state_.HasProtectiveBootsActive())
        armorRatio = 0.35;
    /**
     * @brief Applies the requested damage and records its type.
     * @param amount Amount of damage or health to apply.
     * @param armorRatio The armor ratio value used by this operation.
     * @return The damage value.
     */
    state_.Damage(amount, armorRatio);
    lastDamageType_ = type;
    damageFlashRemaining_ = 0.35;
}

float Duke3DPlayerController::GetDamageFlashAlpha() const noexcept
{
    return static_cast<float>(std::clamp(damageFlashRemaining_ / 0.35, 0.0, 1.0));
}

std::uint8_t Duke3DPlayerController::GetDamageFlashColor() const noexcept
{
    switch (lastDamageType_)
    {
    case Duke3DDamageType::Electric: return 10;
    case Duke3DDamageType::Drowning: return 9;
    case Duke3DDamageType::Fire:
    case Duke3DDamageType::Explosion:
    case Duke3DDamageType::Projectile:
    case Duke3DDamageType::Melee:
    case Duke3DDamageType::Fall:
    case Duke3DDamageType::Generic:
    default: return 14;
    }
}

void Duke3DPlayerController::Heal(std::int32_t amount) noexcept
{
    /**
     * @brief Handles add health for this part of Duke3D.
     * @param amount Amount of damage or health to apply.
     * @return The add health value.
     */
    state_.AddHealth(amount);
}

bool Duke3DPlayerController::TeleportTo(const BuildVector3 &position,
                                        std::int32_t sector,
                                        std::int32_t angle) noexcept
{
    if (!imports_ || !imports_->world || !imports_->geometry || !imports_->view ||
        sector < 0 || static_cast<std::size_t>(sector) >= imports_->world->sectors.size() ||
        /**
         * @brief Handles isfinite for this part of Duke3D.
         * @param x The x value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(position.x) || !std::isfinite(position.y) ||
        /**
         * @brief Handles isfinite for this part of Duke3D.
         * @param z The z value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(position.z))
        return false;

    const std::int32_t actualSector = imports_->geometry->FindSector(
        { position.x, position.y }, sector);
    if (actualSector < 0) return false;

    BuildCamera &camera = imports_->world->camera;
    camera.position = position;
    camera.sector = actualSector;
    camera.angle = angle & 2047;
    verticalSpeed_ = 0.0;
    verticalVelocity_ = 0;
    horizontalVelocityX_ = 0;
    horizontalVelocityY_ = 0;
    movementTicAccumulator_ = 0.0;
    jumpRequested_ = false;
    jumpingToggle_ = false;
    jumpingCounter_ = 0;
    fallingCounter_ = 0;
    hardLandingCounter_ = 0;
    grounded_ = false;
    /**
     * @brief Updates player sprite using the elapsed time.
     * @return The update player sprite value.
     */
    UpdatePlayerSprite();
    /**
     * @brief Sets the camera to the value supplied by the caller.
     * @param camera Camera state to read or update.
     * @return The set camera value.
     */
    imports_->view->SetCamera(camera);
    return true;
}

bool Duke3DPlayerController::CycleInventoryItem(bool reverse) noexcept
{
    const std::size_t count = static_cast<std::size_t>(Duke3DInventoryItem::Count);
    std::size_t current = static_cast<std::size_t>(selectedInventoryItem_);
    for (std::size_t attempt = 0; attempt < count; ++attempt)
    {
        current = reverse ? (current + count - 1) % count : (current + 1) % count;
        const auto item = static_cast<Duke3DInventoryItem>(current);
        if (state_.HasInventoryItem(item))
        {
            selectedInventoryItem_ = item;
            return true;
        }
    }
    return false;
}

bool Duke3DPlayerController::UseSelectedInventoryItem() noexcept
{
    const bool used = state_.UseInventoryItem(selectedInventoryItem_);
    if (used && !state_.HasInventoryItem(selectedInventoryItem_))
        /**
         * @brief Handles cycle inventory item for this part of Duke3D.
         * @return The cycle inventory item value.
         */
        CycleInventoryItem();
    return used;
}

Duke3DInventoryItem Duke3DPlayerController::GetSelectedInventoryItem() const noexcept
{
    return selectedInventoryItem_;
}

bool Duke3DPlayerController::IsDown(BuildKey key) const noexcept
{
    const std::size_t index = static_cast<std::size_t>(key);
    return index < keysDown_.size() && keysDown_[index];
}

void Duke3DPlayerController::UpdateLook(double deltaSeconds)
{
    BuildCamera &camera = imports_->world->camera;
    const double turnRate = 420.0 * deltaSeconds;

    if (IsDown(BuildKey::Left)) camera.angle -= static_cast<std::int32_t>(turnRate);
    if (IsDown(BuildKey::Right)) camera.angle += static_cast<std::int32_t>(turnRate);
    if (IsDown(BuildKey::PageUp)) camera.horizon -= static_cast<std::int32_t>(turnRate);
    if (IsDown(BuildKey::PageDown)) camera.horizon += static_cast<std::int32_t>(turnRate);

    camera.angle += static_cast<std::int32_t>(
        std::lround(static_cast<double>(mouseDeltaX_) * mouseSensitivity_));
    const std::int32_t verticalDelta = invertMouse_ ? mouseDeltaY_ : -mouseDeltaY_;
    camera.horizon = std::clamp(camera.horizon + verticalDelta, 20, 180);
    camera.angle &= 2047;
    mouseDeltaX_ = 0;
    mouseDeltaY_ = 0;
}

bool Duke3DPlayerController::IsOnSpriteBridge(
    const BuildVerticalRange &range) const noexcept
{
    if (!imports_ || !imports_->world || range.floorHit < 0 ||
        (range.floorHit & 0xc000) != 0xc000)
        return false;

    const std::int32_t spriteIndex = range.floorHit - 49152;
    if (spriteIndex < 0 ||
        static_cast<std::size_t>(spriteIndex) >= imports_->world->sprites.size())
        return false;

    const BuildSprite &sprite =
        imports_->world->sprites[static_cast<std::size_t>(spriteIndex)];
    return (sprite.flags & 33u) == 33u;
}

bool Duke3DPlayerController::IsShallowWaterSurface(
    const BuildVerticalRange &range, const BuildSector &sector,
    const BuildCamera &camera) const noexcept
{
    if (!imports_ || !imports_->geometry || sector.lotag != 1 ||
        /**
         * @brief Checks whether on sprite bridge is true.
         * @param range The range value used by this operation.
         * @return The is on sprite bridge value.
         */
        IsOnSpriteBridge(range) || range.floorHit < 0)
        return false;

    // The original only turns lotag 1 into a normal sector when the floor
    // hit is a sector and the player is too far from the true floor.
    const std::int32_t floorHitType = range.floorHit & 0xc000;
    if (floorHitType == 0xc000)
        return true;

    if (floorHitType != 0x4000)
        return false;

    const double trueFloor = imports_->geometry->GetFloorZ(
        camera.sector, camera.position.x, camera.position.y);
    const double floorDistance = std::abs(camera.position.z - trueFloor);
    return floorDistance <= PlayerEyeHeight + 16.0 * 256.0;
}

void Duke3DPlayerController::UpdateHorizontalMovement(double deltaSeconds)
{
    BuildCamera &camera = imports_->world->camera;

    if (state_.GetHealth() <= 0)
    {
        horizontalVelocityX_ = 0;
        horizontalVelocityY_ = 0;
        return;
    }

    if (hardLandingCounter_ > 0)
    {
        horizontalVelocityX_ = 0;
        horizontalVelocityY_ = 0;
        --hardLandingCounter_;
        return;
    }

    std::int32_t forward = 0;
    std::int32_t sideways = 0;
    if (IsDown(BuildKey::W) || IsDown(BuildKey::Up)) forward += 1;
    if (IsDown(BuildKey::S) || IsDown(BuildKey::Down)) forward -= 1;
    if (IsDown(BuildKey::D)) sideways += 1;
    if (IsDown(BuildKey::A)) sideways -= 1;

    const double targetRoll = screenTilting_ == 0 ? 0.0 :
        static_cast<double>(sideways) * (screenTilting_ == 2 ? 6.0 : 3.0);
    const double rollStep = std::clamp(deltaSeconds * 8.0, 0.0, 1.0);
    camera.rollDegrees += (targetRoll - camera.rollDegrees) * rollStep;

    const bool sprintKey = IsDown(BuildKey::LeftShift) || IsDown(BuildKey::RightShift);
    const bool running = alwaysRun_ || sprintKey;
    const std::int32_t keyMove = running ? PlayerRunningInput : PlayerWalkingInput;

    forward *= keyMove;
    sideways *= keyMove;
    forward = std::clamp(forward, -PlayerMaximumMovementInput, PlayerMaximumMovementInput);
    sideways = std::clamp(sideways, -PlayerMaximumMovementInput, PlayerMaximumMovementInput);

    const double angle = static_cast<double>(camera.angle) *
        (FullTurn / AngleUnitsPerTurn);
    const std::int64_t sine = static_cast<std::int64_t>(
        std::lround(std::sin(angle) * 16384.0));
    const std::int64_t cosine = static_cast<std::int64_t>(
        std::lround(std::cos(angle) * 16384.0));

    // Duke3D keeps forward and sideways input independent. Diagonal movement
    // is not normalized, so it can reach a higher total speed.
    const std::int64_t forwardX = ShiftRightArithmetic(
        static_cast<std::int64_t>(forward) * cosine, 9);
    const std::int64_t forwardY = ShiftRightArithmetic(
        static_cast<std::int64_t>(forward) * sine, 9);
    const std::int64_t sideX = ShiftRightArithmetic(
        -static_cast<std::int64_t>(sideways) * sine, 9);
    const std::int64_t sideY = ShiftRightArithmetic(
        static_cast<std::int64_t>(sideways) * cosine, 9);

    const std::int64_t steroidScale =
        /**
         * @brief Handles has steroids active for this part of Duke3D.
         * @return The has steroids active value.
         */
        state_.HasSteroidsActive() && !state_.HasJetpackActive() ? 2 : 1;
    const double movementScale = traversalSpeedScale_ *
        static_cast<double>(steroidScale);
    horizontalVelocityX_ += static_cast<std::int64_t>(std::llround(
        static_cast<double>(forwardX + sideX) * PlayerMovementTicScale * movementScale));
    horizontalVelocityY_ += static_cast<std::int64_t>(std::llround(
        static_cast<double>(forwardY + sideY) * PlayerMovementTicScale * movementScale));

    std::int64_t friction = PlayerBaseFriction;
    const bool crouchPressed = IsDown(BuildKey::LeftControl) ||
        /**
         * @brief Checks whether down is true.
         * @param RightControl The right control value used by this operation.
         * @return The is down value.
         */
        IsDown(BuildKey::RightControl);
    if (grounded_ && crouchPressed)
        friction -= PlayerCrouchFriction;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param underwater_ The underwater_ value used by this operation.
     * @return The if value.
     */
    else if (underwater_)
        friction -= PlayerWaterFriction;

    horizontalVelocityX_ = ApplyPlayerFriction(horizontalVelocityX_, friction);
    horizontalVelocityY_ = ApplyPlayerFriction(horizontalVelocityY_, friction);

    if (horizontalVelocityX_ > -PlayerMinimumVelocity &&
        horizontalVelocityX_ < PlayerMinimumVelocity &&
        horizontalVelocityY_ > -PlayerMinimumVelocity &&
        horizontalVelocityY_ < PlayerMinimumVelocity)
    {
        horizontalVelocityX_ = 0;
        horizontalVelocityY_ = 0;
    }

    if (horizontalVelocityX_ == 0 && horizontalVelocityY_ == 0)
        return;
    if (camera.sector < 0 ||
        static_cast<std::size_t>(camera.sector) >= imports_->world->sectors.size())
        return;

    // The original uses short floor clearance over shallow water and sprite bridges.
    const BuildVerticalRange range = imports_->geometry->GetZRange(
        camera.position, camera.sector, PlayerZRangeDistance, PlayerClipMask);
    const BuildSector &sector =
        imports_->world->sectors[static_cast<std::size_t>(camera.sector)];
    const bool shallowWater = IsShallowWaterSurface(range, sector, camera);
    const bool spriteBridge = IsOnSpriteBridge(range);
    const double floorClearance = shallowWater || spriteBridge
        ? ShallowWaterFloorClearance : PlayerFloorClearance;
    const BuildVector2 movement{
        static_cast<double>(horizontalVelocityX_) / PlayerVelocityPositionScale,
        static_cast<double>(horizontalVelocityY_) / PlayerVelocityPositionScale
    };
    const BuildMoveResult moved = imports_->geometry->ClipMove(
        camera.position, camera.sector, movement, PlayerClipRadius,
        VerticalClearance, floorClearance, PlayerClipMask);
    camera.position = moved.position;
    camera.sector = moved.sector;

    // The normal player path uses the same radius and short clearances here.
    const BuildMoveResult pushed = imports_->geometry->PushMove(
        camera.position, camera.sector, PlayerClipRadius,
        VerticalClearance, ShallowWaterFloorClearance, PlayerClipMask);
    camera.position = pushed.position;
    camera.sector = pushed.sector;
}

void Duke3DPlayerController::UpdateVerticalMovement(double deltaSeconds)
{
    if (state_.GetHealth() <= 0) return;

    BuildCamera &camera = imports_->world->camera;
    if (camera.sector < 0 ||
        static_cast<std::size_t>(camera.sector) >= imports_->world->sectors.size())
        return;

    const BuildSector &sector =
        imports_->world->sectors[static_cast<std::size_t>(camera.sector)];
    BuildVerticalRange range = imports_->geometry->GetZRange(
        camera.position, camera.sector, PlayerZRangeDistance, PlayerClipMask);
    /**
     * @brief Applies hostile floor sprite knockback to the current object or world.
     * @param range The range value used by this operation.
     * @param camera Camera state to read or update.
     * @return The apply hostile floor sprite knockback value.
     */
    ApplyHostileFloorSpriteKnockback(range, camera);
    const bool nativeUnderwater = sector.lotag == 2;
    const bool shallowWater = IsShallowWaterSurface(range, sector, camera);

    if (nativeUnderwater)
    {
        const bool scubaWasActive = state_.HasScubaActive();
        if (scubaWasActive)
            /**
             * @brief Updates scuba time using the elapsed time.
             * @param deltaSeconds Elapsed time in seconds for this update.
             * @return The update scuba time value.
             */
            state_.UpdateScubaTime(deltaSeconds);
        if (state_.UpdateAirSupply(scubaWasActive))
            /**
             * @brief Applies the requested damage and records its type.
             * @param Drowning The drowning value used by this operation.
             * @return The damage value.
             */
            Damage(1, Duke3DDamageType::Drowning);
    } else
    {
        /**
         * @brief Handles reset air supply for this part of Duke3D.
         * @return The reset air supply value.
         */
        state_.ResetAirSupply();
    }

    const double specialFloorLimit = range.floorZ - PlayerEyeHeight;
    const double specialCeilingLimit = range.ceilingZ + VerticalClearance;

    if (nativeUnderwater)
    {
        jumpingCounter_ = 0;
        fallingCounter_ = 0;
        hardLandingCounter_ = 0;
        verticalSpeed_ = 0.0;

        if (IsDown(BuildKey::Space))
        {
            if (verticalVelocity_ > 0) verticalVelocity_ = 0;
            verticalVelocity_ -= 348;
            if (verticalVelocity_ < -(256 * 6))
                verticalVelocity_ = -(256 * 6);
        /**
         * @brief Handles if for this part of Duke3D.
         * @return The if value.
         */
        } else if (IsDown(BuildKey::LeftControl) ||
                   /**
                    * @brief Checks whether down is true.
                    * @param RightControl The right control value used by this operation.
                    * @return The is down value.
                    */
                   IsDown(BuildKey::RightControl))
        {
            if (verticalVelocity_ < 0) verticalVelocity_ = 0;
            verticalVelocity_ += 348;
            if (verticalVelocity_ > 256 * 6)
                verticalVelocity_ = 256 * 6;
        } else
        {
            if (verticalVelocity_ < 0)
            {
                verticalVelocity_ += 256;
                if (verticalVelocity_ > 0) verticalVelocity_ = 0;
            }
            if (verticalVelocity_ > 0)
            {
                verticalVelocity_ -= 256;
                if (verticalVelocity_ < 0) verticalVelocity_ = 0;
            }
        }

        if (verticalVelocity_ > 2048)
            verticalVelocity_ = ShiftRightArithmetic(verticalVelocity_, 1);

        const std::int64_t floorZ =
            static_cast<std::int64_t>(std::llround(range.floorZ));
        const std::int64_t ceilingZ =
            static_cast<std::int64_t>(std::llround(range.ceilingZ));
        const std::int64_t floorLimit = floorZ - (15 * 256);
        const std::int64_t ceilingLimit = ceilingZ + (4 * 256);
        std::int64_t playerZ =
            static_cast<std::int64_t>(std::llround(camera.position.z));

        playerZ += verticalVelocity_;
        if (playerZ > floorLimit)
            playerZ += ShiftRightArithmetic(floorLimit - playerZ, 1);
        if (playerZ < ceilingLimit)
        {
            playerZ = ceilingLimit;
            verticalVelocity_ = 0;
        }

        camera.position.z = static_cast<double>(playerZ);
        jumpRequested_ = false;
        return;
    }

    if (onLadder_ && ladderClimbSpeed_ > 0.0)
    {
        verticalVelocity_ = 0;
        jumpingCounter_ = 0;
        fallingCounter_ = 0;
        hardLandingCounter_ = 0;

        const bool climbUp = IsDown(BuildKey::W) || IsDown(BuildKey::Up) ||
            /**
             * @brief Checks whether down is true.
             * @param Space The space value used by this operation.
             * @return The is down value.
             */
            IsDown(BuildKey::Space);
        const bool climbDown = IsDown(BuildKey::S) || IsDown(BuildKey::Down) ||
            /**
             * @brief Checks whether down is true.
             * @param LeftControl The left control value used by this operation.
             * @return The is down value.
             */
            IsDown(BuildKey::LeftControl) || IsDown(BuildKey::RightControl);
        verticalSpeed_ = climbUp == climbDown ? 0.0 :
            (climbUp ? -ladderClimbSpeed_ : ladderClimbSpeed_);
        camera.position.z += verticalSpeed_ * deltaSeconds;
        camera.position.z = std::clamp(camera.position.z,
            specialCeilingLimit, specialFloorLimit);
        grounded_ = camera.position.z >= specialFloorLimit;
        jumpRequested_ = false;
        return;
    }

    if (state_.HasJetpackActive())
    {
        jumpingCounter_ = 0;
        fallingCounter_ = 0;
        hardLandingCounter_ = 0;
        verticalVelocity_ = 0;
        grounded_ = false;

        const std::uint8_t previousStartupTic = state_.GetJetpackStartupTic();
        const std::uint8_t startupTic = state_.AdvanceJetpackStartupTic();
        std::int64_t playerZ =
            static_cast<std::int64_t>(std::llround(camera.position.z));
        if (previousStartupTic < 11)
            playerZ -= static_cast<std::int64_t>(startupTic) << 7;

        const bool ascend = IsDown(BuildKey::Space);
        const bool descend = IsDown(BuildKey::LeftControl) ||
            /**
             * @brief Checks whether down is true.
             * @param RightControl The right control value used by this operation.
             * @return The is down value.
             */
            IsDown(BuildKey::RightControl);
        if (ascend) playerZ -= 2048;
        if (descend) playerZ += 2048;

        std::int32_t effectiveLotag = sector.lotag;
        if (effectiveLotag == 1 && !shallowWater)
            effectiveLotag = 0;
        const std::int64_t floorClearance =
            (effectiveLotag == 0 || effectiveLotag == 2) ? 32 * 256 : 16 * 256;
        const std::int64_t floorZ =
            static_cast<std::int64_t>(std::llround(range.floorZ));
        const std::int64_t ceilingZ =
            static_cast<std::int64_t>(std::llround(range.ceilingZ));
        const std::int64_t floorLimit = floorZ - floorClearance;
        const std::int64_t ceilingLimit = ceilingZ + (18 * 256);

        if (playerZ > floorLimit)
            playerZ += ShiftRightArithmetic(floorLimit - playerZ, 1);
        if (playerZ < ceilingLimit)
            playerZ = ceilingLimit;

        camera.position.z = static_cast<double>(playerZ);
        jumpRequested_ = false;
        return;
    }
    /**
     * @brief Handles reset jetpack startup tic for this part of Duke3D.
     * @return The reset jetpack startup tic value.
     */
    state_.ResetJetpackStartupTic();

    if (underwater_)
    {
        verticalVelocity_ = 0;
        jumpingCounter_ = 0;
        fallingCounter_ = 0;
        hardLandingCounter_ = 0;

        if (IsDown(BuildKey::Space)) verticalSpeed_ = -520.0;
        /**
         * @brief Handles if for this part of Duke3D.
         * @return The if value.
         */
        else if (IsDown(BuildKey::LeftControl) || IsDown(BuildKey::RightControl))
            verticalSpeed_ = 520.0;
        else verticalSpeed_ *= std::max(0.0, 1.0 - 3.0 * deltaSeconds);
        verticalSpeed_ += Gravity * gravityScale_ * deltaSeconds;
        camera.position.z += verticalSpeed_ * deltaSeconds;
        if (camera.position.z >= specialFloorLimit)
        {
            camera.position.z = specialFloorLimit;
            if (verticalSpeed_ > 0.0) verticalSpeed_ = 0.0;
            grounded_ = true;
        } else grounded_ = false;
        if (camera.position.z < specialCeilingLimit)
        {
            camera.position.z = specialCeilingLimit;
            if (verticalSpeed_ < 0.0) verticalSpeed_ = 0.0;
        }
        jumpRequested_ = false;
        return;
    }

    // Duke3D stores vertical velocity in BUILD Z units per player tic.
    // The original PLAYER.C adds gc + 80; gc is zero in the referenced release.
    const bool spriteBridge = IsOnSpriteBridge(range);
    const std::int64_t floorOffset = shallowWater && !spriteBridge
        ? PlayerShallowWaterGroundOffset : PlayerGroundOffset;
    const std::int64_t floorClearance =
        shallowWater || spriteBridge ? (4 * 256) : (20 * 256);
    const double currentSectorFloor = imports_->geometry->GetFloorZ(
        camera.sector, camera.position.x, camera.position.y);
    const bool floorHitIsNeighborSector = range.floorHit >= 16384 &&
        range.floorHit < 32768 && range.floorHit != camera.sector + 16384;
    const std::int64_t maximumStepUp =
        std::max<std::int64_t>(0, floorOffset - floorClearance);
    if (floorHitIsNeighborSector &&
        range.floorZ < currentSectorFloor - static_cast<double>(maximumStepUp))
    {
        // Do not let a nearby high portal pull the player onto a step they cannot enter.
        range.floorZ = currentSectorFloor;
        range.floorHit = camera.sector + 16384;
    }

    const std::int64_t floorZ = static_cast<std::int64_t>(std::llround(range.floorZ));
    const std::int64_t ceilingZ = static_cast<std::int64_t>(std::llround(range.ceilingZ));
    const std::int64_t floorLimit = floorZ - floorOffset;
    const std::int64_t ceilingLimit = ceilingZ + static_cast<std::int64_t>(VerticalClearance);
    std::int64_t playerZ = static_cast<std::int64_t>(std::llround(camera.position.z));
    const bool jumpDown = IsDown(BuildKey::Space) || jumpRequested_;

    if (playerZ < floorLimit)
    {
        const bool snapToSlope = !jumpDown && grounded_ &&
            (sector.floorFlags & 2u) != 0 &&
            playerZ >= floorLimit - (16 * 256);
        if (snapToSlope)
        {
            playerZ = floorLimit;
        } else
        {
            grounded_ = false;
            verticalVelocity_ += PlayerGravityPerTic;
            if (verticalVelocity_ >= PlayerMaximumFallSpeed)
                verticalVelocity_ = PlayerMaximumFallSpeed;

            if (verticalVelocity_ > 2400 && fallingCounter_ < 255)
                ++fallingCounter_;

            if (playerZ + verticalVelocity_ >= floorLimit && !shallowWater)
            {
                /**
                 * @brief Applies fall impact to the current object or world.
                 * @param floorLimit The floor limit value used by this operation.
                 * @param playerZ The player z value used by this operation.
                 * @return The apply fall impact value.
                 */
                ApplyFallImpact(floorLimit, playerZ);
                if (state_.GetHealth() <= 0)
                {
                    camera.position.z = static_cast<double>(floorLimit);
                    jumpRequested_ = false;
                    return;
                }
            }
        }
    } else
    {
        fallingCounter_ = 0;
        if (!grounded_ && !shallowWater &&
            verticalVelocity_ > PlayerHardLandingMinimumSpeed)
            hardLandingCounter_ = static_cast<std::uint8_t>(
                std::min<std::int64_t>(255, verticalVelocity_ >> 10));

        grounded_ = true;
        if (!shallowWater)
        {
            std::int64_t correction = ShiftRightArithmetic(floorLimit - playerZ, 1);
            if (std::abs(correction) < 256)
                correction = 0;
            playerZ += correction;

            verticalVelocity_ -= 768;
            if (verticalVelocity_ < 0)
                verticalVelocity_ = 0;
        /**
         * @brief Handles if for this part of Duke3D.
         * @param jumpingCounter_ The jumping counter_ value used by this operation.
         * @return The if value.
         */
        } else if (jumpingCounter_ == 0)
        {
            // The original moves the camera toward the water surface while
            // keeping it at least 16 BUILD units above the floor.
            const std::int64_t waterSurfacePosition = floorZ - (floorOffset >> 1);
            playerZ += ShiftRightArithmetic(waterSurfacePosition - playerZ, 1);
            if (playerZ > floorZ - (16 * 256))
            {
                playerZ = floorZ - (16 * 256);
                verticalVelocity_ = ShiftRightArithmetic(verticalVelocity_, 1);
            }
        }

        if (!jumpDown && jumpingToggle_)
            jumpingToggle_ = false;
        /**
         * @brief Handles if for this part of Duke3D.
         * @param jumpingCounter_ The jumping counter_ value used by this operation.
         * @return The if value.
         */
        else if (jumpDown && !jumpingToggle_ && jumpingCounter_ == 0)
        {
            if (floorZ - ceilingZ > PlayerMinimumJumpClearance)
            {
                jumpingCounter_ = 1;
                jumpingToggle_ = true;
            }
        }

        if (jumpingCounter_ > 0 && !jumpDown)
            jumpingToggle_ = false;
    }

    // PLAYER.C moves the player position down by 11 BUILD units while
    // crouch is held. The player sprite still uses the normal PHEIGHT.
    if (IsDown(BuildKey::LeftControl) || IsDown(BuildKey::RightControl))
        playerZ += 2048 + 768;

    if (jumpingCounter_ > 0)
    {
        if (!jumpDown && jumpingToggle_)
            jumpingToggle_ = false;

        if (jumpingCounter_ < PlayerMaximumJumpCounter)
        {
            if (shallowWater && jumpingCounter_ > 768)
            {
                jumpingCounter_ = 0;
                verticalVelocity_ = -512;
            } else
            {
                const std::int32_t sineIndex =
                    (2048 - 128 + jumpingCounter_) & 2047;
                const std::int64_t sine =
                    imports_->world->sineTable[static_cast<std::size_t>(sineIndex)];
                verticalVelocity_ -= sine / 12;
                jumpingCounter_ += PlayerJumpCounterStep;
                grounded_ = false;
            }
        } else
        {
            jumpingCounter_ = 0;
            verticalVelocity_ = 0;
        }
    }

    playerZ += verticalVelocity_;
    if (playerZ < ceilingLimit)
    {
        jumpingCounter_ = 0;
        if (verticalVelocity_ < 0)
        {
            horizontalVelocityX_ = 0;
            horizontalVelocityY_ = 0;
        }
        verticalVelocity_ = 128;
        playerZ = ceilingLimit;
    }

    camera.position.z = static_cast<double>(playerZ);
    jumpRequested_ = false;
}
void Duke3DPlayerController::ApplyHostileFloorSpriteKnockback(
    const BuildVerticalRange &range, const BuildCamera &camera) noexcept
{
    if (!actors_ || range.floorHit < 49152) return;

    const std::int32_t spriteIndex = range.floorHit - 49152;
    if (spriteIndex < 0 ||
        static_cast<std::size_t>(spriteIndex) >= imports_->world->sprites.size() ||
        /**
         * @brief Checks whether actor is true.
         * @return The is actor value.
         */
        !actors_->IsActor(static_cast<std::size_t>(spriteIndex)) ||
        /**
         * @brief Returns the current health.
         * @return The get health value.
         */
        actors_->GetHealth(static_cast<std::size_t>(spriteIndex)) <= 0)
        return;

    const BuildSprite &enemy =
        imports_->world->sprites[static_cast<std::size_t>(spriteIndex)];
    if (enemy.xRepeat <= 24 ||
        std::abs(camera.position.z + PlayerEyeHeight - enemy.position.z) >= 84.0 * 256.0)
        return;

    const std::int32_t angle = imports_->geometry->GetAngle(
        static_cast<std::int32_t>(enemy.position.x - camera.position.x),
        static_cast<std::int32_t>(enemy.position.y - camera.position.y)) & 2047;
    const std::int64_t pushX =
        imports_->world->sineTable[static_cast<std::size_t>((angle + 512) & 2047)] * 16;
    const std::int64_t pushY =
        imports_->world->sineTable[static_cast<std::size_t>(angle & 2047)] * 16;

    // The original pushes the player away from a large enemy directly below.
    horizontalVelocityX_ -= pushX;
    horizontalVelocityY_ -= pushY;
}

void Duke3DPlayerController::ApplyFallImpact(std::int64_t floorLimit,
                                              std::int64_t playerZ) noexcept
{
    if (fallingCounter_ <= 9 || playerZ + verticalVelocity_ < floorLimit)
        return;

    if (fallingCounter_ > 62)
    {
        /**
         * @brief Applies the requested damage and records its type.
         * @param Fall The fall value used by this operation.
         * @return The damage value.
         */
        Damage(state_.GetHealth(), Duke3DDamageType::Fall);
        /**
         * @brief Handles hide player sprite for this part of Duke3D.
         * @return The hide player sprite value.
         */
        HidePlayerSprite();
        verticalVelocity_ = 0;
        horizontalVelocityX_ = 0;
        horizontalVelocityY_ = 0;
        return;
    }

    const std::int32_t randomReduction =
        static_cast<std::int32_t>(state_.NextFallDamageRandom() & 3u);
    /**
     * @brief Applies the requested damage and records its type.
     * @param randomReduction The random reduction value used by this operation.
     * @param Fall The fall value used by this operation.
     * @return The damage value.
     */
    Damage(fallingCounter_ - randomReduction, Duke3DDamageType::Fall);
}

void Duke3DPlayerController::HidePlayerSprite() noexcept
{
    if (!imports_ || !imports_->sprites || playerSprite_ < 0) return;

    BuildSprite *player = imports_->sprites->Get(static_cast<std::size_t>(playerSprite_));
    if (player) player->flags = static_cast<std::uint16_t>(player->flags | 0x8000u);
}

void Duke3DPlayerController::UpdatePlayerSprite() noexcept
{
    if (!imports_ || !imports_->world || !imports_->sprites || playerSprite_ < 0)
        return;

    BuildSprite *player = imports_->sprites->Get(static_cast<std::size_t>(playerSprite_));
    if (!player) return;

    const BuildCamera &camera = imports_->world->camera;
    player->position = camera.position;
    player->position.z += PlayerEyeHeight;
    player->sector = static_cast<std::int16_t>(camera.sector);
    player->angle = static_cast<std::int16_t>(camera.angle & 2047);
}
