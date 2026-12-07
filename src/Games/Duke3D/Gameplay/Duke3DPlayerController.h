#pragma once

#include "../Duke3DPlayerState.h"
#include <Systems/BuildDemoSystem.h>
#include <SDK/BuildGame.h>

#include <algorithm>
#include <array>
#include <cstdint>

struct Duke3DTraversalProfile;
class Duke3DActorSystem;
struct BuildVerticalRange;
struct BuildSector;
struct BuildCamera;
struct BuildSprite;

class Duke3DPlayerController final
{
    static constexpr std::int16_t HoloDukeSpriteTag = 0x484f;
public:
    bool Initialize(const BuildGameImports &imports);
    void Shutdown() noexcept;
    void HandleInput(const BuildInputEvent &event) noexcept;
    void FixedUpdate(double deltaSeconds);
    std::uint32_t GetDmoActionBits(bool firing) const noexcept;
    void ApplyDmoInput(const BuildDmoInput &input, double deltaSeconds);
    // Runs one 1.0/1.1 demo tic: the recorded forward and sideways values are
    // the original world-frame movement input and go through the same thrust
    // and friction model as live play.
    void ApplyLegacyDmoTic(const BuildDmoInput &input);
    void SetMovementOptions(bool alwaysRun, double mouseSensitivity,
                            bool invertMouse, std::uint8_t screenTilting = 1) noexcept;
    void SetTraversalProfile(const Duke3DTraversalProfile &profile) noexcept;
    void SetActorSystem(const Duke3DActorSystem *actors) noexcept;
    void ClearInputState() noexcept;
    bool Respawn() noexcept;

    const Duke3DPlayerState &GetState() const noexcept;
    Duke3DPlayerState &GetMutableState() noexcept;
    const BuildVector3 &GetPreviousPosition() const noexcept { return previousPosition_; }
    bool IsGrounded() const noexcept;
    BuildVector3 GetHorizontalVelocity() const noexcept;
    std::int64_t GetVerticalVelocity() const noexcept { return verticalVelocity_; }
    std::int32_t GetJumpingCounter() const noexcept { return jumpingCounter_; }
    bool IsRunning() const noexcept
    {
        return alwaysRun_ || IsDown(BuildKey::LeftShift) || IsDown(BuildKey::RightShift);
    }
    bool IsJumpHeld() const noexcept { return IsDown(BuildKey::Space) || jumpRequested_; }
    bool IsUseHeld() const noexcept { return IsDown(BuildKey::E); }
    bool IsCrouching() const noexcept;
    std::uint8_t GetPlayerSpriteXRepeat() const noexcept;
    std::int32_t GetPlayerSpriteIndex() const noexcept { return playerSprite_; }
    bool IsKicking() const noexcept
    {
        return state_.GetCurrentWeapon() == Duke3DWeapon::Kick || quickKickRemaining_ > 0.0 || kneeTics_ > 0;
    }
    void StartQuickKick() noexcept;
    bool IsQuickKickActive() const noexcept { return quickKickTicsRemaining_ > 0; }
    bool ConsumeQuickKickFireRequest() noexcept;
    bool TryStartPstomp(std::size_t actorSpriteIndex) noexcept;
    std::int32_t ConsumePstompTarget() noexcept;
    bool IsPstomping() const noexcept { return kneeTics_ > 0; }
    std::int32_t GetKneeTics() const noexcept { return kneeTics_; }
    void SetTipTimer(std::int32_t tics) noexcept
    {
        tipTicsRemaining_ = std::clamp(tics, 0, 26);
    }
    bool IsTipActive() const noexcept { return tipTicsRemaining_ > 0; }
    std::int32_t GetTipTimer() const noexcept { return tipTicsRemaining_; }
    void SetEndGameTimer(std::int32_t tics) noexcept
    {
        endGameTicsRemaining_ = std::max(0, tics);
        endGameRequested_ = endGameTicsRemaining_ == 0;
    }
    std::int32_t GetEndGameTimer() const noexcept { return endGameTicsRemaining_; }
    bool ConsumeEndGameRequest() noexcept;
    void WackView() noexcept;
    void SetPaletteFlash(std::int32_t durationTics, std::int32_t red,
                         std::int32_t green, std::int32_t blue) noexcept;
    float GetPaletteFlashAlpha() const noexcept;
    std::uint8_t GetPaletteFlashRed() const noexcept;
    std::uint8_t GetPaletteFlashGreen() const noexcept;
    std::uint8_t GetPaletteFlashBlue() const noexcept;
    std::uint8_t GetHardLandingCounter() const noexcept;
    std::uint8_t GetFallingCounter() const noexcept;
    void Damage(std::int32_t amount, Duke3DDamageType type = Duke3DDamageType::Generic) noexcept;
    void ApplyRadiusKnockback(std::int32_t angle, std::int32_t damage) noexcept;
    float GetDamageFlashAlpha() const noexcept;
    std::uint8_t GetDamageFlashColor() const noexcept;
    void Heal(std::int32_t amount) noexcept;
    bool TeleportTo(const BuildVector3 &position, std::int32_t sector,
                    std::int32_t angle) noexcept;
    bool CycleInventoryItem(bool reverse = false) noexcept;
    bool UseSelectedInventoryItem();
    void SetHoloDukeTile(std::int32_t tile) noexcept;
    std::int32_t GetHoloDukeSpriteIndex() const noexcept { return holoDukeSprite_; }
    const BuildSprite *GetHoloDukeSprite() const noexcept;
    bool IsHoloDukeActive() const noexcept { return state_.IsHoloDukeOn(); }
    void DestroyHoloDuke() noexcept;
    Duke3DInventoryItem GetSelectedInventoryItem() const noexcept;

private:
    bool IsDown(BuildKey key) const noexcept;
    void AdvancePaletteFlash(double deltaSeconds) noexcept;
    void UpdateActionTimers(double deltaSeconds) noexcept;
    void UpdateLook(double deltaSeconds);
    void UpdateHorizontalMovement(double deltaSeconds);
    void ApplyDmoActionKeys(std::uint32_t bits);
    bool IsHorizontalMovementSuppressed();
    void ApplyHorizontalThrust(std::int64_t inputX, std::int64_t inputY);
    void UpdateVerticalMovement(double deltaSeconds);
    bool IsOnSpriteBridge(const BuildVerticalRange &range) const noexcept;
    bool IsShallowWaterSurface(const BuildVerticalRange &range,
                               const BuildSector &sector,
                               const BuildCamera &camera) const noexcept;
    void UpdatePlayerSprite() noexcept;
    bool UpdateHoloDukeSprite(bool advanceTic = false);
    void RemoveHoloDukeSprite() noexcept;
    void ApplyHostileFloorSpriteKnockback(const BuildVerticalRange &range,
                                         const BuildCamera &camera) noexcept;
    void ApplyFallImpact(std::int64_t floorLimit, std::int64_t playerZ) noexcept;
    void HidePlayerSprite() noexcept;

    const BuildGameImports *imports_ = nullptr;
    Duke3DPlayerState state_;
    const Duke3DActorSystem *actors_ = nullptr;
    std::array<bool, static_cast<std::size_t>(BuildKey::Count)> keysDown_{};
    std::int32_t playerSprite_ = -1;
    std::int32_t holoDukeSprite_ = -1;
    std::int32_t holoDukeTile_ = -1;
    double verticalSpeed_ = 0.0;
    std::int64_t verticalVelocity_ = 0;
    std::int64_t horizontalVelocityX_ = 0;
    std::int64_t horizontalVelocityY_ = 0;
    double movementTicAccumulator_ = 0.0;
    std::int32_t mouseDeltaX_ = 0;
    std::int32_t mouseDeltaY_ = 0;
    bool jumpRequested_ = false;
    bool jumpingToggle_ = false;
    std::int32_t jumpingCounter_ = 0;
    std::int32_t fallingCounter_ = 0;
    std::uint8_t hardLandingCounter_ = 0;
    bool grounded_ = false;
    bool underwater_ = false;
    bool onLadder_ = false;
    double traversalSpeedScale_ = 1.0;
    double gravityScale_ = 1.0;
    double ladderClimbSpeed_ = 0.0;
    double damageFlashRemaining_ = 0.0;
    std::int32_t paletteFlashRemainingTics_ = 0;
    double paletteFlashTicAccumulator_ = 0.0;
    std::uint8_t paletteFlashRed_ = 0;
    std::uint8_t paletteFlashGreen_ = 0;
    std::uint8_t paletteFlashBlue_ = 0;
    double quickKickRemaining_ = 0.0;
    double actionTicAccumulator_ = 0.0;
    std::int32_t quickKickTicsRemaining_ = 0;
    std::int32_t tipTicsRemaining_ = 0;
    bool quickKickFireRequested_ = false;
    std::int32_t kneeTics_ = 0;
    std::int32_t kneeTargetSprite_ = -1;
    std::int32_t pendingPstompTarget_ = -1;
    std::int32_t endGameTicsRemaining_ = 0;
    bool endGameRequested_ = false;
    Duke3DDamageType lastDamageType_ = Duke3DDamageType::Generic;
    bool alwaysRun_ = false;
    bool invertMouse_ = false;
    double mouseSensitivity_ = 2.0;
    std::uint8_t screenTilting_ = 1;
    BuildVector3 previousPosition_{};
    BuildVector3 spawnPosition_{};
    std::int32_t spawnSector_ = -1;
    std::int32_t spawnAngle_ = 0;
    Duke3DInventoryItem selectedInventoryItem_ = Duke3DInventoryItem::Medkit;
};
