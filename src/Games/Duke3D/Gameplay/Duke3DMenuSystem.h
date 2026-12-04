/**
 * @file Duke3DMenuSystem.h
 * @brief Draws the Duke3D menus and handles menu navigation.
 */
#pragma once

#include <SDK/BuildGame.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

class BuildAssetManager;
struct Duke3DSettings;

/**
 * @brief Draws the Duke3D menus and handles menu navigation.
 */
class Duke3DMenuSystem final
{
public:
    /**
     * @brief Lists the values used for screen.
     */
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
        ConfirmQuit
    };

    /**
     * @brief Lists the values used for action.
     */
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

    /**
     * @brief Lists the values used for event.
     */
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
    /**
     * @brief Sets the shareware edition to the value supplied by the caller.
     * @param shareware The shareware value used by this operation.
     */
    void SetSharewareEdition(bool shareware) noexcept;
    // The episode list uses DUKE3D.EPISODE when supplied. Otherwise the game
    // discovers the stock episode start maps present in the mounted data.
    /**
     * @brief Sets the episodes to the value supplied by the caller.
     * @param episodes The episodes value used by this operation.
     */
    void SetEpisodes(std::vector<std::pair<std::string, std::string>> episodes);
    /**
     * @brief Handles open main for this object.
     * @param hasGame The has game value used by this operation.
     */
    void OpenMain(bool hasGame) noexcept;
    /**
     * @brief Handles open pause for this object.
     */
    void OpenPause() noexcept;
    /**
     * @brief Handles open loading for this object.
     * @param title The title value used by this operation.
     * @param showGenericText The show generic text value used by this operation.
     */
    void OpenLoading(std::string title, bool showGenericText = false);
    /**
     * @brief Handles start intro for this object.
     */
    void StartIntro() noexcept;
    /**
     * @brief Sets the parental lock state to the value supplied by the caller.
     * @param locked The locked value used by this operation.
     * @param passwordConfigured The password configured value used by this operation.
     */
    void SetParentalLockState(bool locked, bool passwordConfigured) noexcept;
    /**
     * @brief Returns the current password input.
     * @return Reference to the current password input.
     */
    const std::string &GetPasswordInput() const noexcept;
    /**
     * @brief Handles finish password entry for this object.
     */
    void FinishPasswordEntry() noexcept;
    /**
     * @brief Updates this object's state using the elapsed time.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void Update(double deltaSeconds) noexcept;
    /**
     * @brief Checks whether intro active is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsIntroActive() const noexcept;
    /**
     * @brief Handles consume events for this object.
     * @return The consume events value.
     */
    std::uint32_t ConsumeEvents() noexcept;
    /**
     * @brief Returns the current content page.
     * @return The content page value.
     */
    std::uint8_t GetContentPage() const noexcept;
    /**
     * @brief Handles close for this object.
     */
    void Close() noexcept;
    /**
     * @brief Checks whether open is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsOpen() const noexcept;
    /**
     * @brief Returns the current screen.
     * @return The screen value.
     */
    Screen GetScreen() const noexcept;

    /**
     * @brief Handles the input event received from the host.
     * @param event Input event received from the host.
     * @return The handle input value.
     */
    Action HandleInput(const BuildInputEvent &event) noexcept;
    /**
     * @brief Returns the current selected episode map.
     * @return The selected episode map value.
     */
    std::string GetSelectedEpisodeMap() const;
    /**
     * @brief Returns the current selected slot.
     * @return The selected slot value.
     */
    std::uint32_t GetSelectedSlot() const noexcept;
    /**
     * @brief Returns the current selected difficulty.
     * @return The selected difficulty value.
     */
    std::uint8_t GetSelectedDifficulty() const noexcept;
    /**
     * @brief Returns the current selection.
     * @return The selection value.
     */
    std::size_t GetSelection() const noexcept;

    /**
     * @brief Draws this object's visible content for the current frame.
     * @param view The view value used by this operation.
     * @param assets The assets value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @param settings Settings to apply.
     * @param message Text to show to the player.
     */
    void Render(BuildGameView &view, BuildAssetManager *assets,
                std::uint32_t width, std::uint32_t height,
                const Duke3DSettings &settings,
                const std::string &message = {}) const;

private:
    /**
     * @brief Returns the current item count.
     * @return The item count value.
     */
    std::size_t GetItemCount() const noexcept;
    /**
     * @brief Handles move selection for this object.
     * @param direction The direction value used by this operation.
     */
    void MoveSelection(int direction) noexcept;
    /**
     * @brief Activates the selected menu option or world object.
     * @return The activate value.
     */
    Action Activate() noexcept;
    /**
     * @brief Handles go back for this object.
     */
    void GoBack() noexcept;
    /**
     * @brief Returns the current item label.
     * @param index Index of the requested item.
     * @param settings Settings to apply.
     * @return The item label value.
     */
    std::string GetItemLabel(std::size_t index, const Duke3DSettings &settings) const;
    /**
     * @brief Handles render intro for this object.
     * @param view The view value used by this operation.
     * @param assets The assets value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     */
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
