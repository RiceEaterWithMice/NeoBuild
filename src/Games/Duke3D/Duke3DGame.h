/**
 * @file Duke3DGame.h
 * @brief Handles duke3 d game for the Duke3D game module.
 */
#pragma once

#include "Gameplay/Duke3DActorSystem.h"
#include "Gameplay/Duke3DHud.h"
#include "Gameplay/Duke3DPickupSystem.h"
#include "Gameplay/Duke3DWeaponSystem.h"
#include "Gameplay/Duke3DWorldInteraction.h"
#include "Gameplay/Duke3DWorldSimulation.h"
#include "Gameplay/Duke3DWorldObjectSystem.h"
#include "Gameplay/Duke3DEpisodeSystem.h"
#include "Gameplay/Duke3DGameFlow.h"
#include "Gameplay/Duke3DMenuSystem.h"
#include "Gameplay/Duke3DParentalLockSystem.h"
#include "Gameplay/Duke3DSettings.h"
#include "Gameplay/Duke3DPlayerController.h"
#include "Gameplay/Duke3DTraversalSystem.h"
#include "Gameplay/Duke3DScriptRuntime.h"
#include "Gameplay/Duke3DMapEventSystem.h"
#include "Gameplay/Duke3DSaveSystem.h"
#include "Gameplay/Duke3DSaveSlots.h"
#include <Systems/BuildDemoSystem.h>
#include <Systems/BuildAnmPlayer.h>
#include "Gameplay/Duke3DSoundBank.h"
#include <SDK/BuildGame.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

/**
 * @brief Lists the values used for duke3 d edition.
 */
enum class Duke3DEdition : std::uint8_t
{
    Shareware,
    Registered,
    Atomic
};

/**
 * @brief Provides the duke3 d game operations used by this part of NeoBuild.
 */
class Duke3DGame final : public BuildGame
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports) override;
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept override;
    /**
     * @brief Handles the supplied input event.
     * @param event Input event received from the host.
     */
    void HandleInput(const BuildInputEvent &event) override;
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void FixedUpdate(double deltaSeconds) override;
    /**
     * @brief Updates this object's state using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void Update(double deltaSeconds) override;
    /**
     * @brief Draws this object's visible content for the current frame.
     * @param context The context value used by this operation.
     */
    void Render(const BuildGameFrameContext &context) override;
    /**
     * @brief Updates size-dependent state after the window or viewport changes.
     * @param width Width in pixels.
     * @param height Height in pixels.
     */
    void OnResize(std::uint32_t width, std::uint32_t height) override;

    /**
     * @brief Saves game to the supplied destination.
     * @param path File path used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SaveGame(const std::string &path, std::string *error = nullptr) const;
    /**
     * @brief Loads game from the configured game data.
     * @param path File path used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadGame(const std::string &path, std::string *error = nullptr);

private:
    /**
     * @brief Loads game resources from the configured game data.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadGameResources(std::string *error);
    /**
     * @brief Loads starting map from the configured game data.
     * @param mapName The map name value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadStartingMap(const std::string &mapName, std::string *error);
    /**
     * @brief Handles start gameplay systems for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool StartGameplaySystems();
    /**
     * @brief Handles shutdown gameplay systems for this object.
     */
    void ShutdownGameplaySystems() noexcept;
    /**
     * @brief Handles start map for this object.
     * @param mapName The map name value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool StartMap(const std::string &mapName);
    /**
     * @brief Handles queue map start for this object.
     * @param mapName The map name value used by this operation.
     * @param resetGameFlow The reset game flow value used by this operation.
     * @param completeRespawn The complete respawn value used by this operation.
     */
    void QueueMapStart(const std::string &mapName, bool resetGameFlow = false,
                       bool completeRespawn = false);
    /**
     * @brief Handles queue game load for this object.
     * @param path File path used by this operation.
     */
    void QueueGameLoad(const std::string &path);
    /**
     * @brief Handles complete pending menu operation for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool CompletePendingMenuOperation();
    /**
     * @brief Handles open main menu for this object.
     */
    void OpenMainMenu() noexcept;
    /**
     * @brief Handles play menu sounds for this object.
     */
    void PlayMenuSounds() noexcept;
    /**
     * @brief Handles prepare map sprites for rendering for this object.
     */
    void PrepareMapSpritesForRendering() noexcept;
    /**
     * @brief Loads game sounds from the configured game data.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadGameSounds(std::string *error);
    /**
     * @brief Applies settings to the current object or world.
     */
    void ApplySettings() noexcept;
    /**
     * @brief Applies parental lock to world to the current object or world.
     */
    void ApplyParentalLockToWorld() noexcept;
    /**
     * @brief Saves menu settings to the supplied destination.
     */
    void SaveMenuSettings() noexcept;
    /**
     * @brief Makes console commands available to other parts of the engine.
     */
    void RegisterConsoleCommands();
    /**
     * @brief Handles unregister console commands for this object.
     */
    void UnregisterConsoleCommands() noexcept;
    /**
     * @brief Processes input and updates the related state.
     * @param event Input event received from the host.
     */
    void ProcessInput(const BuildInputEvent &event);
    /**
     * @brief Handles activate near tag for this object.
     */
    void ActivateNearTag();
    /**
     * @brief Starts dmo recording.
     * @param name Name of the item to find.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool BeginDmoRecording(const std::string &name, std::string *error = nullptr);
    /**
     * @brief Finishes dmo recording.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool EndDmoRecording(std::string *error = nullptr);
    /**
     * @brief Starts dmo playback.
     * @param path File path used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool BeginDmoPlayback(const std::string &path, std::string *error = nullptr);
    /**
     * @brief Handles stop dmo playback for this object.
     */
    void StopDmoPlayback() noexcept;
    /**
     * @brief Updates dmo attract using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void UpdateDmoAttract(double deltaSeconds) noexcept;
    /**
     * @brief Loads logo animation from the configured game data.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadLogoAnimation();
    /**
     * @brief Updates logo animation using the elapsed time.
     */
    void UpdateLogoAnimation();
    /**
     * @brief Handles start title intro for this object.
     */
    void StartTitleIntro();

    const BuildGameImports *imports_ = nullptr;
    Duke3DPlayerController player_;
    Duke3DTraversalSystem traversal_;
    Duke3DActorSystem actors_;
    Duke3DWeaponSystem weapons_;
    Duke3DPickupSystem pickups_;
    Duke3DWorldInteraction interactions_;
    Duke3DWorldSimulation worldSimulation_;
    Duke3DWorldObjectSystem worldObjects_;
    Duke3DEpisodeSystem episode_;
    Duke3DGameFlow gameFlow_;
    Duke3DMenuSystem menu_;
    Duke3DSettings settings_;
    Duke3DScriptRuntime scripts_;
    Duke3DMapEventSystem mapEvents_;
    Duke3DSaveSystem saveSystem_;
    BuildDemoSystem *dmo_ = nullptr;
    std::size_t logoAnimationFrame_ = 0;
    bool logoAnimationActive_ = false;
    bool logoAnimationPlayed_ = false;
    Duke3DSoundBank sounds_;
    Duke3DHud hud_;
    std::size_t observedKillCount_ = 0;
    std::size_t observedPickupCount_ = 0;
    std::string startingMap_ = "E1L1.MAP";
    /**
     * @brief Lists the values used for pending menu operation.
     */
    enum class PendingMenuOperation : std::uint8_t
    {
        None,
        StartMap,
        LoadGame
    };

    PendingMenuOperation pendingMenuOperation_ = PendingMenuOperation::None;
    std::string pendingMenuTarget_;
    bool pendingMenuNeedsPresentation_ = false;
    bool pendingMenuResetGameFlow_ = false;
    bool pendingMenuCompleteRespawn_ = false;
    std::string pendingDmoName_;
    std::string menuMessage_;
    Duke3DParentalLockSystem parentalLockSystem_;
    std::uint8_t difficulty_ = 1;
    std::uint8_t dmoPreviousDifficulty_ = 1;
    bool dmoPreviousAlwaysRun_ = false;
    bool dmoPreviousRecordingDemo_ = false;
    double attractIdleSeconds_ = 0.0;
    std::uint8_t attractDemoIndex_ = 0;
    bool dmoPlaybackActive_ = false;
    bool dmoFireHeld_ = false;
    std::uint32_t dmoPreviousActionBits_ = 0;
    Duke3DEdition edition_ = Duke3DEdition::Shareware;
    std::array<std::uint8_t, 768> normalPalette_{};
    bool introPaletteSaved_ = false;
    bool showAutomap_ = false;
    bool requestQuit_ = false;
    bool initialized_ = false;
    bool sessionStarted_ = false;
};
