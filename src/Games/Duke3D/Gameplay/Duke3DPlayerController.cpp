#include "Duke3DPlayerController.h"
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
constexpr double CrouchedEyeHeight = 24.0 * 256.0;
constexpr double PlayerClipRadius = 128.0;
constexpr double VerticalClearance = 4.0 * 256.0;
constexpr double Gravity = 4200.0;
constexpr double JumpSpeed = 1650.0;
constexpr std::uint32_t PlayerClipMask = 0x00010001u;
constexpr std::int16_t PlayerSpriteStatus = 10;
}

bool Duke3DPlayerController::Initialize(const BuildGameImports &imports)
{
    if (!imports.world || !imports.geometry || !imports.sprites || !imports.view)
        return false;

    imports_ = &imports;
    keysDown_.fill(false);
    verticalSpeed_ = 0.0;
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
        imports_->sprites->Destroy(static_cast<std::size_t>(playerSprite_));

    imports_ = nullptr;
    playerSprite_ = -1;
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
    traversalSpeedScale_ = std::clamp(profile.horizontalScale *
        ((profile.underwater && state_.HasScubaActive()) ? 1.25 : 1.0), 0.1, 1.0);
    gravityScale_ = std::clamp(profile.gravityScale, 0.0, 1.0);
    ladderClimbSpeed_ = std::clamp(profile.climbSpeed, 0.0, 10000.0);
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

    keysDown_.fill(false);
    mouseDeltaX_ = 0;
    mouseDeltaY_ = 0;
    jumpRequested_ = false;
    verticalSpeed_ = 0.0;
    grounded_ = false;
    damageFlashRemaining_ = 0.0;
    lastDamageType_ = Duke3DDamageType::Generic;
    selectedInventoryItem_ = Duke3DInventoryItem::Medkit;
    state_.PrepareRespawn();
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

void Duke3DPlayerController::FixedUpdate(double deltaSeconds)
{
    if (!imports_ || !imports_->world || !imports_->geometry) return;

    const double step = std::clamp(deltaSeconds, 0.0, 0.1);
    if (step <= 0.0) return;

    state_.UpdateTimedEffects(step);
    damageFlashRemaining_ = std::max(0.0, damageFlashRemaining_ - step);
    UpdateLook(step);
    UpdateHorizontalMovement(step);
    UpdateVerticalMovement(step);
    UpdatePlayerSprite();

    imports_->view->SetCamera(imports_->world->camera);
}

std::uint32_t Duke3DPlayerController::GetDmoActionBits(bool firing) const noexcept
{
    std::uint32_t bits = 0;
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

void Duke3DPlayerController::ApplyDmoInput(const Duke3DDmoInput &input,
                                           double deltaSeconds)
{
    if (!imports_ || !imports_->world || !imports_->geometry || !imports_->view)
        return;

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
        const bool crouched = (input.bits & (1u << 1)) != 0 &&
            !state_.HasJetpackActive() && !underwater_ && !onLadder_;
        const double clipRadius = crouched ? PlayerClipRadius * 0.75 : PlayerClipRadius;
        const double clearance = crouched ? CrouchedEyeHeight : VerticalClearance;
        const BuildMoveResult moved = imports_->geometry->ClipMove(
            camera.position, camera.sector,
            { static_cast<double>(input.forward) * ticScale,
              static_cast<double>(input.sideways) * ticScale },
            clipRadius, clearance, clearance, PlayerClipMask);
        camera.position = moved.position;
        camera.sector = moved.sector;
        const BuildMoveResult pushed = imports_->geometry->PushMove(
            camera.position, camera.sector, clipRadius, clearance, clearance,
            PlayerClipMask);
        camera.position = pushed.position;
        camera.sector = pushed.sector;
    }

    state_.UpdateTimedEffects(step);
    damageFlashRemaining_ = std::max(0.0, damageFlashRemaining_ - step);
    UpdateVerticalMovement(step);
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
    camera.sector = actualSector;
    camera.angle = angle & 2047;
    verticalSpeed_ = 0.0;
    jumpRequested_ = false;
    grounded_ = false;
    UpdatePlayerSprite();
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

void Duke3DPlayerController::UpdateHorizontalMovement(double deltaSeconds)
{
    BuildCamera &camera = imports_->world->camera;

    double forward = 0.0;
    double sideways = 0.0;
    if (IsDown(BuildKey::W) || IsDown(BuildKey::Up)) forward += 1.0;
    if (IsDown(BuildKey::S) || IsDown(BuildKey::Down)) forward -= 1.0;
    if (IsDown(BuildKey::D)) sideways += 1.0;
    if (IsDown(BuildKey::A)) sideways -= 1.0;

    const double targetRoll = screenTilting_ == 0 ? 0.0 :
        sideways * (screenTilting_ == 2 ? 6.0 : 3.0);
    const double rollStep = std::clamp(deltaSeconds * 8.0, 0.0, 1.0);
    camera.rollDegrees += (targetRoll - camera.rollDegrees) * rollStep;

    if (forward == 0.0 && sideways == 0.0) return;

    const double angle = static_cast<double>(camera.angle) * (FullTurn / AngleUnitsPerTurn);
    const double forwardX = std::cos(angle);
    const double forwardY = std::sin(angle);
    const double rightX = -forwardY;
    const double rightY = forwardX;

    double moveX = forwardX * forward + rightX * sideways;
    double moveY = forwardY * forward + rightY * sideways;
    const double moveLength = std::sqrt(moveX * moveX + moveY * moveY);
    if (moveLength > 0.0)
    {
        moveX /= moveLength;
        moveY /= moveLength;
    }

    const bool sprintKey = IsDown(BuildKey::LeftShift) || IsDown(BuildKey::RightShift);
    const bool running = alwaysRun_ != sprintKey;
    double speed = running ? 1600.0 : 900.0;
    const bool crouched = (IsDown(BuildKey::LeftControl) || IsDown(BuildKey::RightControl)) &&
        !state_.HasJetpackActive() && !underwater_ && !onLadder_;
    if (crouched) speed *= 0.45;
    speed *= traversalSpeedScale_;
    speed *= state_.GetMovementSpeedMultiplier();

    const BuildMoveResult moved = imports_->geometry->ClipMove(
        camera.position, camera.sector,
        { moveX * speed * deltaSeconds, moveY * speed * deltaSeconds },
        crouched ? PlayerClipRadius * 0.75 : PlayerClipRadius,
        crouched ? CrouchedEyeHeight : VerticalClearance,
        crouched ? CrouchedEyeHeight : VerticalClearance, PlayerClipMask);
    camera.position = moved.position;
    camera.sector = moved.sector;

    const BuildMoveResult pushed = imports_->geometry->PushMove(
        camera.position, camera.sector, crouched ? PlayerClipRadius * 0.75 : PlayerClipRadius,
        crouched ? CrouchedEyeHeight : VerticalClearance,
        crouched ? CrouchedEyeHeight : VerticalClearance, PlayerClipMask);
    camera.position = pushed.position;
    camera.sector = pushed.sector;
}

void Duke3DPlayerController::UpdateVerticalMovement(double deltaSeconds)
{
    BuildCamera &camera = imports_->world->camera;
    if (camera.sector < 0 ||
        static_cast<std::size_t>(camera.sector) >= imports_->world->sectors.size())
        return;

    const bool crouched = (IsDown(BuildKey::LeftControl) || IsDown(BuildKey::RightControl)) &&
        !state_.HasJetpackActive() && !underwater_ && !onLadder_;
    const double eyeHeight = crouched ? CrouchedEyeHeight : PlayerEyeHeight;
    const double clearance = crouched ? CrouchedEyeHeight : VerticalClearance;
    const BuildVerticalRange range = imports_->geometry->GetZRange(
        camera.position, camera.sector, crouched ? PlayerClipRadius * 0.75 : PlayerClipRadius,
        PlayerClipMask);
    const double floorLimit = range.floorZ - eyeHeight;
    const double ceilingLimit = range.ceilingZ + clearance;

    if (onLadder_ && ladderClimbSpeed_ > 0.0)
    {
        const bool climbUp = IsDown(BuildKey::W) || IsDown(BuildKey::Up) || IsDown(BuildKey::Space);
        const bool climbDown = IsDown(BuildKey::S) || IsDown(BuildKey::Down) ||
            IsDown(BuildKey::LeftControl) || IsDown(BuildKey::RightControl);
        verticalSpeed_ = climbUp == climbDown ? 0.0 : (climbUp ? -ladderClimbSpeed_ : ladderClimbSpeed_);
        camera.position.z += verticalSpeed_ * deltaSeconds;
        camera.position.z = std::clamp(camera.position.z, ceilingLimit, floorLimit);
        grounded_ = camera.position.z >= floorLimit;
        jumpRequested_ = false;
        return;
    }

    if (state_.HasJetpackActive())
    {
        if (IsDown(BuildKey::Space)) verticalSpeed_ = -900.0;
        else if (IsDown(BuildKey::LeftControl) || IsDown(BuildKey::RightControl))
            verticalSpeed_ = 900.0;
        else verticalSpeed_ *= 0.8;
        jumpRequested_ = false;
        camera.position.z += verticalSpeed_ * deltaSeconds;
        if (camera.position.z >= floorLimit)
        {
            camera.position.z = floorLimit;
            if (verticalSpeed_ > 0.0) verticalSpeed_ = 0.0;
            grounded_ = true;
        } else grounded_ = false;
        if (camera.position.z < ceilingLimit)
        {
            camera.position.z = ceilingLimit;
            if (verticalSpeed_ < 0.0) verticalSpeed_ = 0.0;
        }
        return;
    }

    if (underwater_)
    {
        if (IsDown(BuildKey::Space)) verticalSpeed_ = -520.0;
        else if (IsDown(BuildKey::LeftControl) || IsDown(BuildKey::RightControl))
            verticalSpeed_ = 520.0;
        else verticalSpeed_ *= std::max(0.0, 1.0 - 3.0 * deltaSeconds);
        verticalSpeed_ += Gravity * gravityScale_ * deltaSeconds;
        camera.position.z += verticalSpeed_ * deltaSeconds;
        if (camera.position.z >= floorLimit)
        {
            camera.position.z = floorLimit;
            if (verticalSpeed_ > 0.0) verticalSpeed_ = 0.0;
            grounded_ = true;
        } else grounded_ = false;
        if (camera.position.z < ceilingLimit)
        {
            camera.position.z = ceilingLimit;
            if (verticalSpeed_ < 0.0) verticalSpeed_ = 0.0;
        }
        jumpRequested_ = false;
        return;
    }

    if (jumpRequested_ && grounded_)
    {
        verticalSpeed_ = -JumpSpeed;
        grounded_ = false;
    }
    jumpRequested_ = false;

    verticalSpeed_ += Gravity * deltaSeconds;
    camera.position.z += verticalSpeed_ * deltaSeconds;

    if (camera.position.z >= floorLimit)
    {
        camera.position.z = floorLimit;
        verticalSpeed_ = 0.0;
        grounded_ = true;
    } else
    {
        grounded_ = false;
    }

    if (camera.position.z < ceilingLimit)
    {
        camera.position.z = ceilingLimit;
        if (verticalSpeed_ < 0.0) verticalSpeed_ = 0.0;
    }
}

void Duke3DPlayerController::UpdatePlayerSprite() noexcept
{
    if (!imports_ || !imports_->world || !imports_->sprites || playerSprite_ < 0)
        return;

    BuildSprite *player = imports_->sprites->Get(static_cast<std::size_t>(playerSprite_));
    if (!player) return;

    const BuildCamera &camera = imports_->world->camera;
    player->position = camera.position;
    player->position.z += ((IsDown(BuildKey::LeftControl) || IsDown(BuildKey::RightControl)) &&
        !state_.HasJetpackActive() && !underwater_ && !onLadder_)
        ? CrouchedEyeHeight : PlayerEyeHeight;
    player->sector = static_cast<std::int16_t>(camera.sector);
    player->angle = static_cast<std::int16_t>(camera.angle & 2047);
}
