#pragma once

#include <SDK/BuildGame.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

class BuildAssetManager;
struct Duke3DSettings;

class Duke3DMenuSystem final
{
public:
    enum class Screen : std::uint8_t
    {
        Closed,
        Main,
        Pause,
        Loading,
        Episode,
        Difficulty,
        LoadGame,
        SaveGame,
        Options,
        Help,
        HowToOrder,
        Credits,
        Sounds,
        ParentalLock,
        ParentalPassword,
        ConfirmQuit,
        ConfirmAbort,
        ConfirmTitle
    };

    enum class Action : std::uint8_t
    {
        None,
        Resume,
        StartNewGame,
        ContinueGame,
        LoadSlot,
        SaveSlot,
        RestartLevel,
        ReturnToMainMenu,
        ToggleAlwaysRun,
        ToggleInvertMouse,
        ToggleDetail,
        ToggleShadows,
        CycleScreenTilting,
        ScreenSizeDown,
        ScreenSizeUp,
        BrightnessDown,
        BrightnessUp,
        SensitivityDown,
        SensitivityUp,
        ToggleSound,
        ToggleMusic,
        SoundVolumeDown,
        SoundVolumeUp,
        MusicVolumeDown,
        MusicVolumeUp,
        ToggleDukeTalk,
        ToggleAmbience,
        ToggleReverseStereo,
        ToggleParentalLock,
        SubmitParentalPassword,
        ToggleRecording,
        Quit
    };

    enum Event : std::uint32_t
    {
        NoEvent = 0,
        MenuMoveSound = 1u << 0,
        MenuConfirmSound = 1u << 1,
        MenuBackSound = 1u << 2,
        IntroExplosionFirstSound = 1u << 3,
        IntroExplosionSecondSound = 1u << 4,
        IntroFlyBySound = 1u << 5,
        IntroExplosionFinalSound = 1u << 6,
        IntroFinishSound = 1u << 7,
        IntroDrealmsPalette = 1u << 8,
        IntroTitlePalette = 1u << 9,
        IntroRestorePalette = 1u << 10,
        SkillVoiceEasy = 1u << 11,
        SkillVoiceMedium = 1u << 12,
        SkillVoiceHard = 1u << 13,
        SkillVoiceImpossible = 1u << 14
    };

    // The original main menu uses Help in registered versions and How to Order in shareware.
    void SetSharewareEdition(bool shareware) noexcept;
    // The episode list uses DUKE3D.EPISODE when supplied. Otherwise the game
    // discovers the stock episode start maps present in the mounted data.
    void SetEpisodes(std::vector<std::pair<std::string, std::string>> episodes);
    void OpenMain(bool hasGame) noexcept;
    void OpenPause() noexcept;
    void OpenLoading(std::string title, bool showGenericText = false);
    void StartIntro() noexcept;
    void SetParentalLockState(bool locked, bool passwordConfigured) noexcept;
    const std::string &GetPasswordInput() const noexcept;
    void FinishPasswordEntry() noexcept;
    void Update(double deltaSeconds) noexcept;
    bool IsIntroActive() const noexcept;
    std::uint32_t ConsumeEvents() noexcept;
    std::uint8_t GetContentPage() const noexcept;
    void Close() noexcept;
    bool IsOpen() const noexcept;
    Screen GetScreen() const noexcept;

    Action HandleInput(const BuildInputEvent &event) noexcept;
    std::string GetSelectedEpisodeMap() const;
    std::uint32_t GetSelectedSlot() const noexcept;
    std::uint8_t GetSelectedDifficulty() const noexcept;
    std::size_t GetSelection() const noexcept;

    void Render(BuildGameView &view, BuildAssetManager *assets,
                std::uint32_t width, std::uint32_t height,
                const Duke3DSettings &settings,
                const std::string &message = {}) const;

private:
    std::size_t GetItemCount() const noexcept;
    void MoveSelection(int direction) noexcept;
    Action Activate() noexcept;
    void GoBack() noexcept;
    std::string GetItemLabel(std::size_t index, const Duke3DSettings &settings) const;
    void RenderIntro(BuildGameView &view, BuildAssetManager *assets,
                     std::uint32_t width, std::uint32_t height) const;

    Screen screen_ = Screen::Closed;
    Screen parentScreen_ = Screen::Main;
    Screen optionsParentScreen_ = Screen::Main;
    std::vector<std::pair<std::string, std::string>> episodes_;
    std::size_t selection_ = 0;
    std::size_t selectedEpisode_ = 0;
    std::uint8_t selectedDifficulty_ = 1;
    std::uint32_t selectedSlot_ = 1;
    double animationTimeSeconds_ = 0.0;
    double introElapsedSeconds_ = 0.0;
    std::uint32_t pendingEvents_ = NoEvent;
    std::uint8_t orderPage_ = 0;
    bool introActive_ = false;
    bool hasGame_ = false;
    bool sharewareEdition_ = true;
    std::string loadingTitle_;
    bool loadingShowGenericText_ = false;
    bool parentalLocked_ = false;
    bool parentalPasswordConfigured_ = false;
    std::string passwordInput_;
};
