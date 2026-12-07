#include "Duke3DPlayerController.h"
#include "Duke3DActorSystem.h"
#include "Duke3DTraversalSystem.h"

#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>
#include <Geometry/BuildSpriteSystem.h>

#include <algorithm>
#include <cmath>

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

static std::int64_t ShiftRightArithmetic(std::int64_t value, unsigned int shift) noexcept
{
    const std::int64_t divisor = std::int64_t{ 1 } << shift;
    if (value >= 0) return value / divisor;
    return -(((-value) + divisor - 1) / divisor);
}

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
    previousPosition_ = world.camera.position;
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
    player.xRepeat = 64;
    player.yRepeat = 64;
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
    RemoveHoloDukeSprite();
    if (imports_ && playerSprite_ >= 0 && imports_->sprites)
        imports_->sprites->Destroy(static_cast<std::size_t>(playerSprite_));

    imports_ = nullptr;
    actors_ = nullptr;
    playerSprite_ = -1;
    holoDukeSprite_ = -1;
    holoDukeTile_ = -1;
    previousPosition_ = {};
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
    paletteFlashRemainingTics_ = 0;
    paletteFlashTicAccumulator_ = 0.0;
    paletteFlashRed_ = 0;
    paletteFlashGreen_ = 0;
    paletteFlashBlue_ = 0;
    quickKickRemaining_ = 0.0;
    actionTicAccumulator_ = 0.0;
    quickKickTicsRemaining_ = 0;
    tipTicsRemaining_ = 0;
    quickKickFireRequested_ = false;
    kneeTics_ = 0;
    kneeTargetSprite_ = -1;
    pendingPstompTarget_ = -1;
    endGameTicsRemaining_ = 0;
    endGameRequested_ = false;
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

void Duke3DPlayerController::StartQuickKick() noexcept
{
    quickKickTicsRemaining_ = 14;
    quickKickRemaining_ = 14.0 / 26.0;
    quickKickFireRequested_ = false;
}

bool Duke3DPlayerController::ConsumeQuickKickFireRequest() noexcept
{
    const bool requested = quickKickFireRequested_;
    quickKickFireRequested_ = false;
    return requested;
}

bool Duke3DPlayerController::TryStartPstomp(std::size_t actorSpriteIndex) noexcept
{
    if (!imports_ || !imports_->world || !imports_->geometry || !imports_->sprites ||
        kneeTics_ != 0 || playerSprite_ < 0)
        return false;

    const BuildSprite *playerSprite = imports_->sprites->Get(
        static_cast<std::size_t>(playerSprite_));
    const BuildSprite *actor = imports_->sprites->Get(actorSpriteIndex);
    if (!playerSprite || !actor || playerSprite->xRepeat < 40 ||
        playerSprite->sector < 0 || actor->sector < 0)
        return false;

    const BuildCamera &camera = imports_->world->camera;
    const BuildVector3 actorEye{
        actor->position.x,
        actor->position.y,
        actor->position.z - 4.0 * 256.0
    };
    const BuildVector3 playerTarget{
        camera.position.x,
        camera.position.y,
        camera.position.z + 16.0 * 256.0
    };
    if (!imports_->geometry->CanSee(actorEye, actor->sector,
                                    playerTarget, camera.sector))
        return false;

    kneeTics_ = 1;
    kneeTargetSprite_ = static_cast<std::int32_t>(std::min<std::size_t>(
        actorSpriteIndex, static_cast<std::size_t>(INT32_MAX)));
    if (kneeTargetSprite_ < 0) kneeTargetSprite_ = -1;
    return kneeTargetSprite_ >= 0;
}

std::int32_t Duke3DPlayerController::ConsumePstompTarget() noexcept
{
    const std::int32_t target = pendingPstompTarget_;
    pendingPstompTarget_ = -1;
    return target;
}

bool Duke3DPlayerController::ConsumeEndGameRequest() noexcept
{
    const bool requested = endGameRequested_;
    endGameRequested_ = false;
    return requested;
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
    paletteFlashRemainingTics_ = 0;
    paletteFlashTicAccumulator_ = 0.0;
    paletteFlashRed_ = 0;
    paletteFlashGreen_ = 0;
    paletteFlashBlue_ = 0;
    quickKickRemaining_ = 0.0;
    actionTicAccumulator_ = 0.0;
    quickKickTicsRemaining_ = 0;
    tipTicsRemaining_ = 0;
    quickKickFireRequested_ = false;
    kneeTics_ = 0;
    kneeTargetSprite_ = -1;
    pendingPstompTarget_ = -1;
    endGameTicsRemaining_ = 0;
    endGameRequested_ = false;
    lastDamageType_ = Duke3DDamageType::Generic;
    selectedInventoryItem_ = Duke3DInventoryItem::Medkit;
    state_.PrepareRespawn();
    RemoveHoloDukeSprite();
    return true;
}

void Duke3DPlayerController::HandleInput(const BuildInputEvent &event) noexcept
{
    if (!imports_) return;
    if (event.type == BuildInputEventType::FocusLost)
    {
        ClearInputState();
        return;
    }
    if (state_.GetHealth() <= 0)
    {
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
            else if (event.key == BuildKey::B)
                CycleInventoryItem();
            else if (event.key == BuildKey::V)
                UseSelectedInventoryItem();
        }
    } else if (event.type == BuildInputEventType::MouseMoved)
    {
        mouseDeltaX_ += event.deltaX;
        mouseDeltaY_ += event.deltaY;
    }
}

void Duke3DPlayerController::UpdateActionTimers(double deltaSeconds) noexcept
{
    if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0) return;
    actionTicAccumulator_ += std::min(deltaSeconds, 0.1) * 26.0;
    while (actionTicAccumulator_ + 1.0e-9 >= 1.0)
    {
        actionTicAccumulator_ -= 1.0;
        if (tipTicsRemaining_ > 0)
            --tipTicsRemaining_;
        if (quickKickTicsRemaining_ > 0)
        {
            --quickKickTicsRemaining_;
            if (quickKickTicsRemaining_ == 8)
                quickKickFireRequested_ = true;
        }
        if (kneeTics_ > 0)
        {
            const BuildSprite *target = kneeTargetSprite_ >= 0 && imports_ && imports_->sprites
                ? imports_->sprites->Get(static_cast<std::size_t>(kneeTargetSprite_))
                : nullptr;
            if (target && imports_->world && imports_->geometry)
            {
                const std::int32_t targetAngle = imports_->geometry->GetAngle(
                    static_cast<std::int32_t>(target->position.x - imports_->world->camera.position.x),
                    static_cast<std::int32_t>(target->position.y - imports_->world->camera.position.y));
                std::int32_t angleDelta = (targetAngle - imports_->world->camera.angle) & 2047;
                if (angleDelta > 1023) angleDelta -= 2048;
                imports_->world->camera.angle =
                    (imports_->world->camera.angle + angleDelta / 4) & 2047;
            }
            ++kneeTics_;
            if (kneeTics_ > 15)
            {
                pendingPstompTarget_ = kneeTargetSprite_;
                kneeTargetSprite_ = -1;
                kneeTics_ = 0;
            }
        }
        if (endGameTicsRemaining_ > 0)
        {
            --endGameTicsRemaining_;
            if (endGameTicsRemaining_ == 0)
                endGameRequested_ = true;
        }
        state_.AdvanceHoloDukeTic();
        UpdateHoloDukeSprite(true);
    }
    quickKickRemaining_ = static_cast<double>(quickKickTicsRemaining_) / 26.0;
}

void Duke3DPlayerController::FixedUpdate(double deltaSeconds)
{
    if (!imports_ || !imports_->world || !imports_->geometry) return;

    const double step = std::clamp(deltaSeconds, 0.0, 0.1);
    if (step <= 0.0) return;
    AdvancePaletteFlash(step);

    if (state_.GetHealth() <= 0)
    {
        previousPosition_ = imports_->world->camera.position;
        ClearInputState();
        horizontalVelocityX_ = 0;
        horizontalVelocityY_ = 0;
        verticalVelocity_ = 0;
        verticalSpeed_ = 0.0;
        movementTicAccumulator_ = 0.0;
        hardLandingCounter_ = 0;
        actionTicAccumulator_ = 0.0;
        quickKickTicsRemaining_ = 0;
        quickKickRemaining_ = 0.0;
        tipTicsRemaining_ = 0;
        quickKickFireRequested_ = false;
        kneeTics_ = 0;
        kneeTargetSprite_ = -1;
        pendingPstompTarget_ = -1;
        endGameTicsRemaining_ = 0;
        endGameRequested_ = false;
        DestroyHoloDuke();
        UpdatePlayerSprite();
        imports_->view->SetCamera(imports_->world->camera);
        return;
    }

    state_.UpdateTimedEffects(step, false);
    damageFlashRemaining_ = std::max(0.0, damageFlashRemaining_ - step);
    UpdateHoloDukeSprite();
    UpdateActionTimers(step);
    UpdateLook(step);

    movementTicAccumulator_ += step;
    while (movementTicAccumulator_ + 1.0e-9 >= PlayerPhysicsTicSeconds)
    {
        previousPosition_ = imports_->world->camera.position;
        // Duke3D resolves floor/ceiling contact before applying horizontal thrust.
        UpdateVerticalMovement(PlayerPhysicsTicSeconds);
        if (state_.GetHealth() <= 0)
        {
            horizontalVelocityX_ = 0;
            horizontalVelocityY_ = 0;
            movementTicAccumulator_ = 0.0;
            break;
        }
        UpdateHorizontalMovement(PlayerPhysicsTicSeconds);
        movementTicAccumulator_ -= PlayerPhysicsTicSeconds;
    }
    UpdatePlayerSprite();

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
        ClearInputState();
        return;
    }

    const double step = std::clamp(deltaSeconds, 0.0, 0.1);
    if (step <= 0.0) return;
    AdvancePaletteFlash(step);
    constexpr double DmoTicsPerSecond = 26.0;
    const double ticScale = step * DmoTicsPerSecond;

    ApplyDmoActionKeys(input.bits);

    BuildCamera &camera = imports_->world->camera;
    previousPosition_ = camera.position;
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

    state_.UpdateTimedEffects(step);
    damageFlashRemaining_ = std::max(0.0, damageFlashRemaining_ - step);
    UpdateActionTimers(step);
    UpdateHoloDukeSprite();
    UpdateVerticalMovement(step);
    UpdatePlayerSprite();
    imports_->view->SetCamera(camera);
}

void Duke3DPlayerController::ApplyDmoActionKeys(std::uint32_t bits)
{
    const bool jumpDown = (bits & (1u << 0)) != 0;
    const bool wasJumpDown = IsDown(BuildKey::Space);
    keysDown_[static_cast<std::size_t>(BuildKey::Space)] = jumpDown;
    keysDown_[static_cast<std::size_t>(BuildKey::LeftControl)] = (bits & (1u << 1)) != 0;
    keysDown_[static_cast<std::size_t>(BuildKey::LeftShift)] = (bits & (1u << 5)) != 0;
    keysDown_[static_cast<std::size_t>(BuildKey::PageUp)] =
        (bits & ((1u << 3) | (1u << 13))) != 0;
    keysDown_[static_cast<std::size_t>(BuildKey::PageDown)] =
        (bits & ((1u << 4) | (1u << 14))) != 0;
    keysDown_[static_cast<std::size_t>(BuildKey::E)] =
        (bits & (1u << 29)) != 0;
    jumpRequested_ = jumpDown && !wasJumpDown;
}

void Duke3DPlayerController::ApplyLegacyDmoTic(const BuildDmoInput &input)
{
    if (!imports_ || !imports_->world || !imports_->geometry || !imports_->view)
        return;
    if (state_.GetHealth() <= 0)
    {
        ClearInputState();
        return;
    }

    ApplyDmoActionKeys(input.bits);

    BuildCamera &camera = imports_->world->camera;
    previousPosition_ = camera.position;

    // Turning is the recorded value doubled per tic, reduced by an eighth
    // under water. Vertical look only follows the recording at half strength.
    std::int32_t turn = static_cast<std::int32_t>(input.angle) * 2;
    if (underwater_) turn -= turn >> 3;
    camera.angle = (camera.angle + turn) & 2047;
    camera.horizon = std::clamp(camera.horizon + (static_cast<std::int32_t>(input.horizon) >> 1),
                                20, 180);

    AdvancePaletteFlash(PlayerPhysicsTicSeconds);
    state_.UpdateTimedEffects(PlayerPhysicsTicSeconds);
    damageFlashRemaining_ = std::max(0.0, damageFlashRemaining_ - PlayerPhysicsTicSeconds);
    UpdateActionTimers(PlayerPhysicsTicSeconds);
    UpdateHoloDukeSprite();
    UpdateVerticalMovement(PlayerPhysicsTicSeconds);
    if (state_.GetHealth() > 0 && !IsHorizontalMovementSuppressed())
        ApplyHorizontalThrust(input.forward, input.sideways);
    UpdatePlayerSprite();
    imports_->view->SetCamera(camera);
}

const Duke3DPlayerState &Duke3DPlayerController::GetState() const noexcept
{
    return state_;
}

Duke3DPlayerState &Duke3DPlayerController::GetMutableState() noexcept
{
    return state_;
}

bool Duke3DPlayerController::IsGrounded() const noexcept
{
    return grounded_;
}

BuildVector3 Duke3DPlayerController::GetHorizontalVelocity() const noexcept
{
    return {
        static_cast<double>(horizontalVelocityX_) / PlayerVelocityPositionScale,
        static_cast<double>(horizontalVelocityY_) / PlayerVelocityPositionScale,
        0.0
    };
}

bool Duke3DPlayerController::IsCrouching() const noexcept
{
    return IsDown(BuildKey::LeftControl) || IsDown(BuildKey::RightControl);
}

std::uint8_t Duke3DPlayerController::GetPlayerSpriteXRepeat() const noexcept
{
    if (!imports_ || !imports_->sprites || playerSprite_ < 0) return 0;
    const BuildSprite *sprite = imports_->sprites->Get(
        static_cast<std::size_t>(playerSprite_));
    return sprite ? sprite->xRepeat : 0;
}

std::uint8_t Duke3DPlayerController::GetHardLandingCounter() const noexcept
{
    return hardLandingCounter_;
}

std::uint8_t Duke3DPlayerController::GetFallingCounter() const noexcept
{
    return static_cast<std::uint8_t>(std::clamp(fallingCounter_, 0, 255));
}

void Duke3DPlayerController::WackView() noexcept
{
    if (!imports_ || !imports_->world || !imports_->view) return;

    // Atomic's forceplayerangle raises the view horizon before the next
    // player-look update. The current camera interface has no roll field.
    BuildCamera &camera = imports_->world->camera;
    camera.horizon = std::clamp(camera.horizon + 64, 0, 200);
    imports_->view->SetCamera(camera);
}


void Duke3DPlayerController::ApplyRadiusKnockback(
    std::int32_t angle, std::int32_t damage) noexcept
{
    if (!imports_ || !imports_->world || damage <= 0) return;

    const std::size_t direction =
        static_cast<std::size_t>(angle & 2047);
    const auto &sine = imports_->world->sineTable;
    // Atomic adds damage * sine * 4 to the player's 16.14 movement velocity.
    horizontalVelocityX_ += static_cast<std::int64_t>(damage) *
        sine[(direction + 512u) & 2047u] * 4;
    horizontalVelocityY_ += static_cast<std::int64_t>(damage) *
        sine[direction] * 4;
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

void Duke3DPlayerController::AdvancePaletteFlash(double deltaSeconds) noexcept
{
    if (paletteFlashRemainingTics_ <= 0 || !std::isfinite(deltaSeconds) ||
        deltaSeconds <= 0.0)
        return;

    paletteFlashTicAccumulator_ += deltaSeconds * 26.0;
    const double elapsedTics = std::floor(paletteFlashTicAccumulator_ + 1.0e-9);
    if (elapsedTics <= 0.0) return;

    const std::int32_t wholeTics = static_cast<std::int32_t>(std::min(
        elapsedTics, static_cast<double>(INT32_MAX)));
    paletteFlashRemainingTics_ = std::max(0, paletteFlashRemainingTics_ - wholeTics);
    paletteFlashTicAccumulator_ = paletteFlashRemainingTics_ > 0
        ? std::max(0.0, paletteFlashTicAccumulator_ - wholeTics) : 0.0;
}

void Duke3DPlayerController::SetPaletteFlash(std::int32_t durationTics,
                                             std::int32_t red,
                                             std::int32_t green,
                                             std::int32_t blue) noexcept
{
    paletteFlashRemainingTics_ = std::max(0, durationTics);
    paletteFlashTicAccumulator_ = 0.0;
    paletteFlashRed_ = static_cast<std::uint8_t>(std::clamp(red, 0, 255));
    paletteFlashGreen_ = static_cast<std::uint8_t>(std::clamp(green, 0, 255));
    paletteFlashBlue_ = static_cast<std::uint8_t>(std::clamp(blue, 0, 255));
}

float Duke3DPlayerController::GetPaletteFlashAlpha() const noexcept
{
    if (paletteFlashRemainingTics_ <= 0) return 0.0f;
    const std::uint32_t remainingTics = static_cast<std::uint32_t>(
        std::min(paletteFlashRemainingTics_, 255));
    return static_cast<float>((remainingTics | 128u) / 256.0);
}

std::uint8_t Duke3DPlayerController::GetPaletteFlashRed() const noexcept
{
    return paletteFlashRed_;
}

std::uint8_t Duke3DPlayerController::GetPaletteFlashGreen() const noexcept
{
    return paletteFlashGreen_;
}

std::uint8_t Duke3DPlayerController::GetPaletteFlashBlue() const noexcept
{
    return paletteFlashBlue_;
}

void Duke3DPlayerController::Heal(std::int32_t amount) noexcept
{
    state_.AddHealth(amount);
}

bool Duke3DPlayerController::TeleportTo(const BuildVector3 &position,
                                        std::int32_t sector,
                                        std::int32_t angle) noexcept
{
    if (!imports_ || !imports_->world || !imports_->geometry || !imports_->view ||
        sector < 0 || static_cast<std::size_t>(sector) >= imports_->world->sectors.size() ||
        !std::isfinite(position.x) || !std::isfinite(position.y) ||
        !std::isfinite(position.z))
        return false;

    const std::int32_t actualSector = imports_->geometry->FindSector(
        { position.x, position.y }, sector);
    if (actualSector < 0) return false;

    BuildCamera &camera = imports_->world->camera;
    camera.position = position;
    previousPosition_ = position;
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
    UpdatePlayerSprite();
    imports_->view->SetCamera(camera);
    return true;
}

const BuildSprite *Duke3DPlayerController::GetHoloDukeSprite() const noexcept
{
    if (!imports_ || !imports_->sprites || !state_.IsHoloDukeOn() ||
        holoDukeSprite_ < 0)
        return nullptr;
    const BuildSprite *sprite = imports_->sprites->Get(
        static_cast<std::size_t>(holoDukeSprite_));
    if (!sprite || sprite->status != 10 || sprite->texture != holoDukeTile_ ||
        sprite->hitag != HoloDukeSpriteTag)
        return nullptr;
    return sprite;
}

void Duke3DPlayerController::DestroyHoloDuke() noexcept
{
    state_.SetHoloDukeOn(false);
    RemoveHoloDukeSprite();
}

void Duke3DPlayerController::SetHoloDukeTile(std::int32_t tile) noexcept
{
    holoDukeTile_ = tile >= 0 && tile <= INT16_MAX ? tile : -1;
    if (holoDukeTile_ < 0)
    {
        state_.SetHoloDukeOn(false);
        RemoveHoloDukeSprite();
    }
}

void Duke3DPlayerController::RemoveHoloDukeSprite() noexcept
{
    if (imports_ && imports_->sprites && holoDukeSprite_ >= 0)
    {
        BuildSprite *sprite = imports_->sprites->Get(static_cast<std::size_t>(holoDukeSprite_));
        if (sprite && sprite->status == 10 && sprite->hitag == HoloDukeSpriteTag)
        {
            // Keep the slot stable because actor and projectile systems store sprite indexes.
            sprite->texture = -1;
            sprite->flags = static_cast<std::uint16_t>(sprite->flags | 0x8000u);
            sprite->xRepeat = 0;
            sprite->yRepeat = 0;
            sprite->xVelocity = 0;
            sprite->zVelocity = 0;
            sprite->extra = 0;
        }
    }
    holoDukeSprite_ = -1;
}

bool Duke3DPlayerController::UpdateHoloDukeSprite(bool advanceTic)
{
    if (!imports_ || !imports_->world || !imports_->sprites || !imports_->geometry)
        return false;
    if (!state_.IsHoloDukeOn())
    {
        RemoveHoloDukeSprite();
        return true;
    }
    if (holoDukeTile_ < 0 || playerSprite_ < 0) return false;

    BuildSprite *hologram = nullptr;
    if (holoDukeSprite_ >= 0)
        hologram = imports_->sprites->Get(static_cast<std::size_t>(holoDukeSprite_));
    if (!hologram || hologram->status != 10 ||
        hologram->texture != holoDukeTile_ ||
        hologram->hitag != HoloDukeSpriteTag)
    {
        holoDukeSprite_ = -1;

        // A saved hologram is already in the restored map; find it before creating another one.
        for (std::size_t index = 0; index < imports_->world->sprites.size(); ++index)
        {
            BuildSprite *candidate = imports_->sprites->Get(index);
            if (candidate && candidate->status == 10 &&
                candidate->hitag == HoloDukeSpriteTag)
            {
                hologram = candidate;
                holoDukeSprite_ = static_cast<std::int32_t>(index);
                if (candidate->texture < 0)
                {
                    const BuildSprite *player = imports_->sprites->Get(
                        static_cast<std::size_t>(playerSprite_));
                    if (!player || player->sector < 0) return false;
                    candidate->position = player->position;
                    candidate->sector = player->sector;
                    candidate->texture = static_cast<std::int16_t>(holoDukeTile_);
                    candidate->shade = player->shade;
                    candidate->palette = player->palette;
                    candidate->clipDistance = 40;
                    candidate->xRepeat = 0;
                    candidate->yRepeat = 0;
                    candidate->flags = 0;
                    candidate->angle = player->angle;
                    candidate->owner = -1;
                    candidate->extra = 0;
                    candidate->yVelocity = static_cast<std::int16_t>(
                        std::min<std::int32_t>(playerSprite_, INT16_MAX));
                }
                break;
            }
        }
    }

    if (!hologram)
    {
        const BuildSprite *player = imports_->sprites->Get(
            static_cast<std::size_t>(playerSprite_));
        if (!player || player->sector < 0) return false;

        BuildSprite newHologram;
        newHologram.position = player->position;
        newHologram.sector = player->sector;
        newHologram.status = 10;
        newHologram.texture = static_cast<std::int16_t>(holoDukeTile_);
        newHologram.shade = player->shade;
        newHologram.palette = player->palette;
        newHologram.clipDistance = 40;
        newHologram.xRepeat = 0;
        newHologram.yRepeat = 0;
        newHologram.angle = player->angle;
        newHologram.owner = -1;
        newHologram.extra = 0;
        newHologram.yVelocity = static_cast<std::int16_t>(std::min<std::int32_t>(
            playerSprite_, INT16_MAX));
        newHologram.hitag = HoloDukeSpriteTag;
        const std::int32_t created = imports_->sprites->Create(newHologram);
        if (created < 0) return false;
        holoDukeSprite_ = created;
        hologram = imports_->sprites->Get(static_cast<std::size_t>(created));
        if (!hologram) return false;
    }

    if (!advanceTic) return true;

    const BuildSprite *player = imports_->sprites->Get(
        static_cast<std::size_t>(playerSprite_));
    if (!player || hologram->sector < 0 ||
        static_cast<std::size_t>(hologram->sector) >= imports_->world->sectors.size())
        return false;

    hologram->flags = 0;
    if (hologram->xRepeat < 42)
    {
        hologram->xRepeat = static_cast<std::uint8_t>(
            std::min(42, static_cast<int>(hologram->xRepeat) + 4));
        hologram->flags = static_cast<std::uint16_t>(hologram->flags | 2u);
    } else
        hologram->xRepeat = 42;

    if (hologram->yRepeat < 36)
        hologram->yRepeat = static_cast<std::uint8_t>(
            std::min(36, static_cast<int>(hologram->yRepeat) + 4));
    else
    {
        hologram->yRepeat = 36;
        const BuildSector &sector =
            imports_->world->sectors[static_cast<std::size_t>(hologram->sector)];
        if (sector.lotag != 2)
        {
            BuildVerticalRange range;
            const BuildVector3 rangePosition{
                hologram->position.x, hologram->position.y,
                hologram->position.z - 1.0 * 256.0
            };
            range = imports_->geometry->GetZRange(
                rangePosition, hologram->sector, 127.0, PlayerClipMask);
            if (std::isfinite(range.floorZ))
            {
                const double floorLimit = range.floorZ - 1.0 * 256.0;
                if (hologram->position.z < floorLimit)
                {
                    const std::int32_t gravity = actors_
                        ? actors_->GetGravityConstant() : 176;
                    if (hologram->zVelocity < 6144)
                        hologram->zVelocity = static_cast<std::int16_t>(
                            std::min(6144, static_cast<int>(hologram->zVelocity) + gravity));
                    else
                        hologram->zVelocity = 6144;
                    hologram->position.z += hologram->zVelocity;
                }
                if (hologram->position.z >= floorLimit)
                {
                    hologram->position.z = floorLimit;
                    hologram->zVelocity = 0;
                }
            }
        }
        if (hologram->zVelocity == 0 && sector.lotag == 1)
            hologram->position.z += 32.0 * 256.0;
    }

    if (hologram->extra < 8)
    {
        hologram->xVelocity = 128;
        hologram->angle = player->angle;
        ++hologram->extra;
    } else
        hologram->angle = static_cast<std::int16_t>((2047 - player->angle) & 2047);

    const std::int32_t updatedSector = imports_->geometry->FindSector(
        { hologram->position.x, hologram->position.y }, hologram->sector);
    if (updatedSector >= 0)
        hologram->sector = static_cast<std::int16_t>(updatedSector);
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

bool Duke3DPlayerController::UseSelectedInventoryItem()
{
    if (selectedInventoryItem_ == Duke3DInventoryItem::HoloDuke)
    {
        if (holoDukeTile_ < 0 || !imports_ || !imports_->world ||
            !imports_->sprites || !state_.GetHoloDukeAmount())
            return false;
        const bool used = state_.UseInventoryItem(selectedInventoryItem_);
        if (!used) return false;
        if (!UpdateHoloDukeSprite())
        {
            state_.SetHoloDukeOn(false);
            RemoveHoloDukeSprite();
            return false;
        }
        return true;
    }

    const bool used = state_.UseInventoryItem(selectedInventoryItem_);
    if (used && !state_.HasInventoryItem(selectedInventoryItem_))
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

    if (IsHorizontalMovementSuppressed()) return;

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

    ApplyHorizontalThrust(forwardX + sideX, forwardY + sideY);
}

bool Duke3DPlayerController::IsHorizontalMovementSuppressed()
{
    if (state_.GetHealth() <= 0)
    {
        horizontalVelocityX_ = 0;
        horizontalVelocityY_ = 0;
        return true;
    }

    if (hardLandingCounter_ > 0)
    {
        horizontalVelocityX_ = 0;
        horizontalVelocityY_ = 0;
        --hardLandingCounter_;
        return true;
    }
    return false;
}

void Duke3DPlayerController::ApplyHorizontalThrust(std::int64_t inputX, std::int64_t inputY)
{
    BuildCamera &camera = imports_->world->camera;

    const std::int64_t steroidScale =
        state_.HasSteroidsActive() && !state_.HasJetpackActive() ? 2 : 1;
    const double movementScale = traversalSpeedScale_ *
        static_cast<double>(steroidScale);
    horizontalVelocityX_ += static_cast<std::int64_t>(std::llround(
        static_cast<double>(inputX) * PlayerMovementTicScale * movementScale));
    horizontalVelocityY_ += static_cast<std::int64_t>(std::llround(
        static_cast<double>(inputY) * PlayerMovementTicScale * movementScale));

    std::int64_t friction = PlayerBaseFriction;
    const bool crouchPressed = IsDown(BuildKey::LeftControl) ||
        IsDown(BuildKey::RightControl);
    if (grounded_ && crouchPressed)
        friction -= PlayerCrouchFriction;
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
    ApplyHostileFloorSpriteKnockback(range, camera);
    const bool nativeUnderwater = sector.lotag == 2;
    const bool shallowWater = IsShallowWaterSurface(range, sector, camera);

    if (nativeUnderwater)
    {
        const bool scubaWasActive = state_.HasScubaActive();
        if (scubaWasActive)
            state_.UpdateScubaTime(deltaSeconds);
        if (state_.UpdateAirSupply(scubaWasActive))
            Damage(1, Duke3DDamageType::Drowning);
    } else
    {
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
        } else if (IsDown(BuildKey::LeftControl) ||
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
            IsDown(BuildKey::Space);
        const bool climbDown = IsDown(BuildKey::S) || IsDown(BuildKey::Down) ||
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
    state_.ResetJetpackStartupTic();

    if (underwater_)
    {
        verticalVelocity_ = 0;
        jumpingCounter_ = 0;
        fallingCounter_ = 0;
        hardLandingCounter_ = 0;

        if (IsDown(BuildKey::Space)) verticalSpeed_ = -520.0;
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
        !actors_->IsActor(static_cast<std::size_t>(spriteIndex)) ||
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
        Damage(state_.GetHealth(), Duke3DDamageType::Fall);
        HidePlayerSprite();
        verticalVelocity_ = 0;
        horizontalVelocityX_ = 0;
        horizontalVelocityY_ = 0;
        return;
    }

    const std::int32_t randomReduction =
        static_cast<std::int32_t>(state_.NextFallDamageRandom() & 3u);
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
