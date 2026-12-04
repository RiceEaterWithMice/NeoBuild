/**
 * @file Duke3DPlayerController.h
 * @brief Tracks player input and applies movement, damage and inventory actions.
 */
#pragma once

#include "../Duke3DPlayerState.h"
#include <Systems/BuildDemoSystem.h>
#include <SDK/BuildGame.h>

#include <array>
#include <cstdint>

struct Duke3DTraversalProfile;
class Duke3DActorSystem;
struct BuildVerticalRange;
struct BuildSector;
struct BuildCamera;

/**
 * @brief Tracks player input and applies movement, damage and inventory actions.
 */
class Duke3DPlayerController final
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;
    /**
     * @brief Handles the input event received from the host.
     * @param event Input event received from the host.
     */
    void HandleInput(const BuildInputEvent &event) noexcept;
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void FixedUpdate(double deltaSeconds);
    /**
     * @brief Builds the action bits written to the next DMO demo frame.
     * @param firing Set to true when the player is firing.
     * @return The dmo action bits value.
     */
    std::uint32_t GetDmoActionBits(bool firing) const noexcept;
    /**
     * @brief Applies the recorded DMO input to the player for the given time step.
     * @param input Recorded DMO input to apply to the player.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void ApplyDmoInput(const BuildDmoInput &input, double deltaSeconds);
    /**
     * @brief Updates the running, mouse and camera-tilt settings used by the player.
     * @param alwaysRun Whether the player should always move at running speed.
     * @param mouseSensitivity Scale applied to mouse movement.
     * @param invertMouse Whether vertical mouse movement should be reversed.
     * @param screenTilting Amount of camera tilt used while moving.
     */
    void SetMovementOptions(bool alwaysRun, double mouseSensitivity,
                            bool invertMouse, std::uint8_t screenTilting = 1) noexcept;
    /**
     * @brief Sets the movement rules used for water, ladders and other special surfaces.
     * @param profile Movement rules for water, ladders and other special surfaces.
     */
    void SetTraversalProfile(const Duke3DTraversalProfile &profile) noexcept;
    /**
     * @brief Connects the actor system used for sprite-based movement checks.
     * @param actors Actor system used for sprite movement checks.
     */
    void SetActorSystem(const Duke3DActorSystem *actors) noexcept;
    /**
     * @brief Clears the keys and buttons currently held by the player.
     */
    void ClearInputState() noexcept;
    /**
     * @brief Returns the player to the saved spawn point.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Respawn() noexcept;

    /**
     * @brief Returns the current state.
     * @return Reference to the current state.
     */
    const Duke3DPlayerState &GetState() const noexcept;
    /**
     * @brief Returns the current state so the caller can update it.
     * @return Reference to the current mutable state.
     */
    Duke3DPlayerState &GetMutableState() noexcept;
    /**
     * @brief Checks whether grounded is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsGrounded() const noexcept;
    /**
     * @brief Returns the current hard landing counter.
     * @return The hard landing counter value.
     */
    std::uint8_t GetHardLandingCounter() const noexcept;
    /**
     * @brief Returns the current falling counter.
     * @return The falling counter value.
     */
    std::uint8_t GetFallingCounter() const noexcept;
    /**
     * @brief Applies the requested damage and records its type.
     * @param amount Amount of damage or health to apply.
     * @param type Damage or event type to apply.
     */
    void Damage(std::int32_t amount, Duke3DDamageType type = Duke3DDamageType::Generic) noexcept;
    /**
     * @brief Returns the current damage flash alpha.
     * @return The damage flash alpha value.
     */
    float GetDamageFlashAlpha() const noexcept;
    /**
     * @brief Returns the current damage flash color.
     * @return The damage flash color value.
     */
    std::uint8_t GetDamageFlashColor() const noexcept;
    /**
     * @brief Restores the requested amount of health.
     * @param amount Amount of damage or health to apply.
     */
    void Heal(std::int32_t amount) noexcept;
    /**
     * @brief Moves the player to the supplied position, sector and angle.
     * @param position Destination position in world coordinates.
     * @param sector Index of the map sector for this position.
     * @param angle Direction in Build's angle units.
     * @return true when the operation succeeds; otherwise false.
     */
    bool TeleportTo(const BuildVector3 &position, std::int32_t sector,
                    std::int32_t angle) noexcept;
    /**
     * @brief Handles cycle inventory item for this object.
     * @param reverse Set to true to move backward through the list.
     * @return true when the operation succeeds; otherwise false.
     */
    bool CycleInventoryItem(bool reverse = false) noexcept;
    /**
     * @brief Handles use selected inventory item for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool UseSelectedInventoryItem() noexcept;
    /**
     * @brief Returns the current selected inventory item.
     * @return The selected inventory item value.
     */
    Duke3DInventoryItem GetSelectedInventoryItem() const noexcept;

private:
    /**
     * @brief Checks whether down is true.
     * @param key The key value used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    bool IsDown(BuildKey key) const noexcept;
    /**
     * @brief Updates look using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void UpdateLook(double deltaSeconds);
    /**
     * @brief Updates horizontal movement using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void UpdateHorizontalMovement(double deltaSeconds);
    /**
     * @brief Updates vertical movement using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void UpdateVerticalMovement(double deltaSeconds);
    /**
     * @brief Checks whether on sprite bridge is true.
     * @param range The range value used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    bool IsOnSpriteBridge(const BuildVerticalRange &range) const noexcept;
    /**
     * @brief Checks whether shallow water surface is true.
     * @param range The range value used by this operation.
     * @param sector Index of the map sector for this position.
     * @param camera Camera state to read or update.
     * @return true when the condition is met; otherwise false.
     */
    bool IsShallowWaterSurface(const BuildVerticalRange &range,
                               const BuildSector &sector,
                               const BuildCamera &camera) const noexcept;
    /**
     * @brief Updates player sprite using the elapsed time.
     */
    void UpdatePlayerSprite() noexcept;
    /**
     * @brief Applies hostile floor sprite knockback to the current object or world.
     * @param range The range value used by this operation.
     * @param camera Camera state to read or update.
     */
    void ApplyHostileFloorSpriteKnockback(const BuildVerticalRange &range,
                                         const BuildCamera &camera) noexcept;
    /**
     * @brief Applies fall impact to the current object or world.
     * @param floorLimit The floor limit value used by this operation.
     * @param playerZ The player z value used by this operation.
     */
    void ApplyFallImpact(std::int64_t floorLimit, std::int64_t playerZ) noexcept;
    /**
     * @brief Handles hide player sprite for this object.
     */
    void HidePlayerSprite() noexcept;

    const BuildGameImports *imports_ = nullptr;
    Duke3DPlayerState state_;
    const Duke3DActorSystem *actors_ = nullptr;
    std::array<bool, static_cast<std::size_t>(BuildKey::Count)> keysDown_{};
    std::int32_t playerSprite_ = -1;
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
    Duke3DDamageType lastDamageType_ = Duke3DDamageType::Generic;
    bool alwaysRun_ = false;
    bool invertMouse_ = false;
    double mouseSensitivity_ = 2.0;
    std::uint8_t screenTilting_ = 1;
    BuildVector3 spawnPosition_{};
    std::int32_t spawnSector_ = -1;
    std::int32_t spawnAngle_ = 0;
    Duke3DInventoryItem selectedInventoryItem_ = Duke3DInventoryItem::Medkit;
};
