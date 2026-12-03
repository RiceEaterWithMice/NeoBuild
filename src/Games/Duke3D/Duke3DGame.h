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
#include "Gameplay/Duke3DReplaySystem.h"
#include <Systems/BuildDemoSystem.h>
#include <Resources/BuildAnmAnimation.h>
#include "Gameplay/Duke3DSoundBank.h"
#include <SDK/BuildGame.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

enum class Duke3DEdition : std::uint8_t
{
    Shareware,
    Registered,
    Atomic
};

class Duke3DGame final : public BuildGame
{
public:
    bool Initialize(const BuildGameImports &imports) override;
    void Shutdown() noexcept override;
    void HandleInput(const BuildInputEvent &event) override;
    void FixedUpdate(double deltaSeconds) override;
    void Update(double deltaSeconds) override;
    void Render(const BuildGameFrameContext &context) override;
    void OnResize(std::uint32_t width, std::uint32_t height) override;

    bool SaveGame(const std::string &path, std::string *error = nullptr) const;
    bool LoadGame(const std::string &path, std::string *error = nullptr);

private:
    bool LoadGameResources(std::string *error);
    bool LoadStartingMap(const std::string &mapName, std::string *error);
    bool StartGameplaySystems();
    void ShutdownGameplaySystems() noexcept;
    bool StartMap(const std::string &mapName);
    void OpenMainMenu() noexcept;
    void PlayMenuSounds() noexcept;
    void PrepareMapSpritesForRendering() noexcept;
    bool LoadGameSounds(std::string *error);
    void ApplySettings() noexcept;
    void ApplyParentalLockToWorld() noexcept;
    void SaveMenuSettings() noexcept;
    void RegisterConsoleCommands();
    void UnregisterConsoleCommands() noexcept;
    void ProcessInput(const BuildInputEvent &event);
    void ActivateNearTag();
    bool BeginDmoRecording(const std::string &name, std::string *error = nullptr);
    bool EndDmoRecording(std::string *error = nullptr);
    bool BeginDmoPlayback(const std::string &path, std::string *error = nullptr);
    void StopDmoPlayback() noexcept;
    void UpdateDmoAttract(double deltaSeconds) noexcept;
    bool LoadLogoAnimation();
    void UpdateLogoAnimation(double deltaSeconds);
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
    Duke3DReplaySystem replay_;
    BuildDemoSystem *dmo_ = nullptr;
    BuildAnmAnimation logoAnimation_;
    std::vector<std::uint8_t> logoFramePixels_;
    double logoAnimationElapsed_ = 0.0;
    std::size_t logoAnimationFrame_ = 0;
    bool logoAnimationActive_ = false;
    bool logoAnimationPlayed_ = false;
    Duke3DSoundBank sounds_;
    Duke3DHud hud_;
    std::size_t observedKillCount_ = 0;
    std::size_t observedPickupCount_ = 0;
    std::string startingMap_ = "E1L1.MAP";
    std::string pendingDemoName_;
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
