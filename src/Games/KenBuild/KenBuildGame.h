/**
 * @file KenBuildGame.h
 * @brief Connects the KenBuild gameplay systems to the engine's game-module interface.
 */
#pragma once

#include <SDK/BuildGame.h>

#include "Gameplay/KenBuildHud.h"
#include "Gameplay/KenBuildInteractionSystem.h"
#include "Gameplay/KenBuildPlayerController.h"
#include "Gameplay/KenBuildSound.h"

#include <cstdint>

/**
 * @brief Connects the KenBuild gameplay systems to the engine's game-module interface.
 */
class KenBuildGame final : public BuildGame
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports The imports used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports) override;
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept override;
    /**
     * @brief Handles the supplied input event.
     * @param event The event used by this operation.
     */
    void HandleInput(const BuildInputEvent &event) override;
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param deltaSeconds The delta seconds used by this operation.
     */
    void FixedUpdate(double deltaSeconds) override;
    /**
     * @brief Updates this object's state using the elapsed time.
     * @param deltaSeconds The delta seconds used by this operation.
     */
    void Update(double deltaSeconds) override;
    /**
     * @brief Draws this object's visible content for the current frame.
     * @param context The context used by this operation.
     */
    void Render(const BuildGameFrameContext &context) override;
    /**
     * @brief Updates size-dependent state after the window or viewport changes.
     * @param width The width used by this operation.
     * @param height The height used by this operation.
     */
    void OnResize(std::uint32_t width, std::uint32_t height) override;

private:
    /**
     * @brief Loads game resources from the configured game data.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadGameResources();
    /**
     * @brief Creates a new player and returns it to the caller.
     * @return true when the operation succeeds; otherwise false.
     */
    bool CreatePlayer();
    /**
     * @brief Loads optional voxel assets from the configured game data.
     */
    void LoadOptionalVoxelAssets();

    const BuildGameImports *imports_ = nullptr;
    KenBuildPlayerController player_;
    KenBuildInteractionSystem interactions_;
    KenBuildHud hud_;
    KenBuildSound sound_;
    std::int32_t playerSprite_ = -1;
    bool showAutomap_ = false;
    bool initialized_ = false;
};
