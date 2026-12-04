/**
 * @file Duke3DMenuSystem.cpp
 * @brief Draws the Duke3D menus and handles menu navigation.
 */
#include "Duke3DMenuSystem.h"

#include "Duke3DSettings.h"

#include <Assets/BuildAssetManager.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
// These IDs are the original Duke3D menu, title-card and font tiles in the ART banks.
// The Plutonium Pak sprite and logo animation are optional full-game assets.
constexpr std::uint32_t MainMenuBackgroundTile = 1141;
constexpr std::uint32_t MenuScreenTile = 2456;
constexpr std::uint32_t LoadingScreenTile = 3281;
constexpr std::uint32_t MenuBarTile = 2457;
constexpr std::uint32_t OrderingFirstTile = 3270;
constexpr std::uint8_t OrderingPageCount = 4;
constexpr std::uint32_t HelpStoryTile = 3280;
constexpr std::uint32_t HelpControlsTile = 2445;
constexpr std::uint32_t CreditsFirstTile = 2504;
constexpr std::uint32_t SliderBarTile = 2489;
constexpr std::uint32_t SliderKnobTile = 2490;
constexpr std::uint8_t HelpPageCount = 2;
constexpr std::uint8_t CreditsPageCount = 3;
constexpr std::uint32_t DukeLogoTile = 2499;
constexpr std::uint32_t RealmsIntroTile = 2492;
constexpr std::uint32_t BetaIntroTile = 2493;
constexpr std::uint32_t DukeTitleTile = 2497;
constexpr std::uint32_t ThreeDeeTitleTile = 2498;
constexpr std::uint32_t PlutoTitleTile = 2502;
constexpr std::uint32_t PlutoMenuTile = 2503;
constexpr std::uint32_t BigFontFirstTile = 2940;
constexpr std::uint32_t MiniFontFirstTile = 3072;
constexpr std::uint32_t BigPeriodTile = 3002;
constexpr std::uint32_t BigCommaTile = 3003;
constexpr std::uint32_t BigExclamationTile = 3004;
constexpr std::uint32_t BigQuestionTile = 3005;
constexpr std::uint32_t BigSemicolonTile = 3006;
constexpr std::uint32_t BigColonTile = 3007;
constexpr std::uint32_t BigApostropheTile = 3022;
constexpr std::uint32_t BigHyphenTile = 2929;
constexpr std::uint32_t MenuCursorFirstTile = 2813;
constexpr std::uint32_t MenuCursorFrameCount = 7;
constexpr float MenuWidth = 320.0f;
constexpr float MenuHeight = 200.0f;
constexpr double RealmsIntroDuration = 7.0;
constexpr double TitleIntroDuration = (860.0 + 120.0) / 120.0;
constexpr double IntroDuration = RealmsIntroDuration + TitleIntroDuration;
constexpr float FullTitleScale = 0.9375f;
constexpr double Pi = 3.14159265358979323846;

/**
 * @brief Handles has menu tile for this part of Duke3D.
 * @param assets The assets value used by this operation.
 * @param tileIndex The tile index value used by this operation.
 * @return true when the condition is met; otherwise false.
 */
bool HasMenuTile(BuildAssetManager *assets, std::uint32_t tileIndex)
{
    if (!assets) return false;
    const BuildTile *tile = assets->GetTile(tileIndex);
    return tile && tile->width > 0 && tile->height > 0 &&
        static_cast<std::uint64_t>(tile->width) * tile->height == tile->pixels.size();
}

/**
 * @brief Draws menu tile using the supplied position and size.
 * @param view The view value used by this operation.
 * @param assets The assets value used by this operation.
 * @param tileIndex The tile index value used by this operation.
 * @param centerX The center x value used by this operation.
 * @param centerY The center y value used by this operation.
 * @param scale The scale value used by this operation.
 * @param angleRadians The angle radians value used by this operation.
 * @param shade The shade value used by this operation.
 * @param palette Palette index used to draw the image.
 */
void DrawMenuTile(BuildGameView &view, BuildAssetManager *assets,
                  std::uint32_t tileIndex, float centerX, float centerY,
                  float scale, float angleRadians = 0.0f, std::int8_t shade = 0,
                  std::uint8_t palette = 0)
{
    if (!assets)
        throw std::runtime_error("Duke3D menu requires the asset manager");
    const BuildTile *tile = assets->GetTile(tileIndex);
    if (!tile || tile->width == 0 || tile->height == 0 ||
        static_cast<std::uint64_t>(tile->width) * tile->height != tile->pixels.size())
        throw std::runtime_error("Duke3D menu is missing required ART tile " +
                                 std::to_string(tileIndex));

    const float width = static_cast<float>(tile->width) * scale;
    const float height = static_cast<float>(tile->height) * scale;
    if (width <= 0.0f || height <= 0.0f) return;
    /**
     * @brief Draws rotated tile using the supplied position and size.
     * @param tileIndex The tile index value used by this operation.
     * @param palette Palette index used to draw the image.
     * @param shade The shade value used by this operation.
     * @param centerX The center x value used by this operation.
     * @param centerY The center y value used by this operation.
     * @param width Width in pixels.
     * @param height Height in pixels.
     * @param angleRadians The angle radians value used by this operation.
     * @return The draw rotated tile value.
     */
    view.DrawRotatedTile(tileIndex, palette, shade, centerX, centerY,
                         width, height, angleRadians);
}

/**
 * @brief Handles big glyph for character for this part of Duke3D.
 * @param character The character value used by this operation.
 * @return The big glyph for character value.
 */
std::uint32_t BigGlyphForCharacter(char character) noexcept
{
    const unsigned char value = static_cast<unsigned char>(character);
    const char upper = static_cast<char>(std::toupper(value));
    if (upper >= 'A' && upper <= 'Z')
        return BigFontFirstTile + static_cast<std::uint32_t>(upper - 'A');
    if (upper >= '0' && upper <= '9')
        return 2930u + static_cast<std::uint32_t>(upper - '0');

    switch (upper)
    {
    case '-': return BigHyphenTile;
    case '.': return BigPeriodTile;
    case ',': return BigCommaTile;
    case '!': return BigExclamationTile;
    case '?': return BigQuestionTile;
    case ';': return BigSemicolonTile;
    case ':': return BigColonTile;
    case '\'': return BigApostropheTile;
    default: return 0;
    }
}

/**
 * @brief Handles measure big text for this part of Duke3D.
 * @param assets The assets value used by this operation.
 * @param text The text value used by this operation.
 * @param scale The scale value used by this operation.
 * @return The measure big text value.
 */
float MeasureBigText(BuildAssetManager *assets, const std::string &text, float scale)
{
    float width = 0.0f;
    for (const char character : text)
    {
        if (character == ' ')
        {
            width += 5.0f;
            continue;
        }

        const std::uint32_t tileIndex = BigGlyphForCharacter(character);
        const BuildTile *tile = tileIndex != 0 && assets
            /**
             * @brief Returns the current tile.
             * @param tileIndex The tile index value used by this operation.
             * @return The get tile value.
             */
            ? assets->GetTile(tileIndex) : nullptr;
        if (tile && tile->width > 0 && tile->height > 0)
            width += static_cast<float>(tile->width - 1);
        else
            width += 5.0f;
    }
    return width * scale;
}

/**
 * @brief Draws duke big text using the supplied position and size.
 * @param view The view value used by this operation.
 * @param assets The assets value used by this operation.
 * @param anchorX The anchor x value used by this operation.
 * @param baselineY The baseline y value used by this operation.
 * @param text The text value used by this operation.
 * @param scale The scale value used by this operation.
 * @param centered The centered value used by this operation.
 * @param palette Palette index used to draw the image.
 * @param shade The shade value used by this operation.
 */
void DrawDukeBigText(BuildGameView &view, BuildAssetManager *assets,
                     float anchorX, float baselineY, const std::string &text,
                     float scale, bool centered = true,
                     std::uint8_t palette = 0, std::int8_t shade = 0)
{
    if (!assets || text.empty()) return;

    float x = anchorX;
    if (centered)
        x -= (MeasureBigText(assets, text, scale) + 10.0f * scale) * 0.5f;

    const float topY = baselineY - 12.0f * scale;
    for (const char character : text)
    {
        if (character == ' ')
        {
            x += 5.0f * scale;
            continue;
        }

        const std::uint32_t tileIndex = BigGlyphForCharacter(character);
        const BuildTile *tile = tileIndex != 0 ? assets->GetTile(tileIndex) : nullptr;
        if (!tile || tile->width == 0 || tile->height == 0 ||
            static_cast<std::uint64_t>(tile->width) * tile->height != tile->pixels.size())
        {
            x += 5.0f * scale;
            continue;
        }

        const float glyphWidth = static_cast<float>(tile->width) * scale;
        const float glyphHeight = static_cast<float>(tile->height) * scale;
        /**
         * @brief Draws rotated tile using the supplied position and size.
         * @param tileIndex The tile index value used by this operation.
         * @param palette Palette index used to draw the image.
         * @param shade The shade value used by this operation.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @param glyphWidth The glyph width value used by this operation.
         * @param glyphHeight The glyph height value used by this operation.
         * @param f The f value used by this operation.
         * @return The draw rotated tile value.
         */
        view.DrawRotatedTile(tileIndex, palette, shade,
            x + glyphWidth * 0.5f, topY + glyphHeight * 0.5f,
            glyphWidth, glyphHeight, 0.0f);
        x += static_cast<float>(tile->width) * scale;
    }
}

/**
 * @brief Draws duke mini text using the supplied position and size.
 * @param view The view value used by this operation.
 * @param assets The assets value used by this operation.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @param text The text value used by this operation.
 * @param scale The scale value used by this operation.
 * @param centered The centered value used by this operation.
 * @param palette Palette index used to draw the image.
 * @param shade The shade value used by this operation.
 */
void DrawDukeMiniText(BuildGameView &view, BuildAssetManager *assets,
                      float x, float y, const std::string &text,
                      float scale = 1.0f, bool centered = false,
                      std::uint8_t palette = 0, std::int8_t shade = 0)
{
    if (!assets || text.empty()) return;

    float measuredWidth = 0.0f;
    for (const char character : text)
        measuredWidth += (character == ' ' ? 5.0f : 4.0f) * scale;
    if (centered)
        x -= measuredWidth * 0.5f;

    for (const char character : text)
    {
        if (character == ' ')
        {
            x += 5.0f * scale;
            continue;
        }

        const unsigned char value = static_cast<unsigned char>(character);
        const char upper = static_cast<char>(std::toupper(value));
        const std::uint32_t tileIndex =
            MiniFontFirstTile + static_cast<std::uint32_t>(
                upper >= '!' ? upper - '!' : 0);
        const BuildTile *tile = assets->GetTile(tileIndex);
        if (tile && tile->width > 0 && tile->height > 0 &&
            static_cast<std::uint64_t>(tile->width) * tile->height == tile->pixels.size())
        {
            const float width = static_cast<float>(tile->width) * scale;
            const float height = static_cast<float>(tile->height) * scale;
            /**
             * @brief Draws rotated tile using the supplied position and size.
             * @param tileIndex The tile index value used by this operation.
             * @param palette Palette index used to draw the image.
             * @param shade The shade value used by this operation.
             * @param f The f value used by this operation.
             * @param f The f value used by this operation.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @param f The f value used by this operation.
             * @return The draw rotated tile value.
             */
            view.DrawRotatedTile(tileIndex, palette, shade,
                x + width * 0.5f, y + height * 0.5f, width, height, 0.0f);
        }
        x += 4.0f * scale;
    }
}

/**
 * @brief Draws full screen menu tile using the supplied position and size.
 * @param view The view value used by this operation.
 * @param assets The assets value used by this operation.
 * @param tileIndex The tile index value used by this operation.
 * @param width Width in pixels.
 * @param height Height in pixels.
 */
void DrawFullScreenMenuTile(BuildGameView &view, BuildAssetManager *assets,
                               std::uint32_t tileIndex,
                               std::uint32_t width, std::uint32_t height)
{
    if (width == 0 || height == 0) return;
    if (!assets)
        throw std::runtime_error("Duke3D menu requires the asset manager");
    const BuildTile *tile = assets->GetTile(tileIndex);
    if (!tile || tile->width == 0 || tile->height == 0 ||
        static_cast<std::uint64_t>(tile->width) * tile->height != tile->pixels.size())
        throw std::runtime_error("Duke3D menu is missing required ART tile " +
                                 std::to_string(tileIndex));

    /**
     * @brief Draws rotated tile using the supplied position and size.
     * @param tileIndex The tile index value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @param f The f value used by this operation.
     * @return The draw rotated tile value.
     */
    view.DrawRotatedTile(tileIndex, 0, 0,
        static_cast<float>(width) * 0.5f, static_cast<float>(height) * 0.5f,
        static_cast<float>(width), static_cast<float>(height), 0.0f);
}

/**
 * @brief Draws menu cursor using the supplied position and size.
 * @param view The view value used by this operation.
 * @param assets The assets value used by this operation.
 * @param rowY The row y value used by this operation.
 * @param scale The scale value used by this operation.
 * @param offsetX The offset x value used by this operation.
 * @param offsetY The offset y value used by this operation.
 * @param animationTimeSeconds The animation time seconds value used by this operation.
 */
void DrawMenuCursor(BuildGameView &view, BuildAssetManager *assets,
                    float rowY, float scale, float offsetX, float offsetY,
                    double animationTimeSeconds)
{
    const std::uint32_t frame = MenuCursorFirstTile +
        static_cast<std::uint32_t>(static_cast<std::uint64_t>(
            std::max(0.0, animationTimeSeconds) * 15.0) % MenuCursorFrameCount);
    const std::uint32_t frameOffset = frame - MenuCursorFirstTile;
    const std::uint32_t reverseFrame = MenuCursorFirstTile +
        MenuCursorFrameCount - 1u - ((MenuCursorFrameCount - 1u + frameOffset) %
                                     MenuCursorFrameCount);
    if (HasMenuTile(assets, frame))
        /**
         * @brief Draws menu tile using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param frame The frame value used by this operation.
         * @param scale The scale value used by this operation.
         * @param scale The scale value used by this operation.
         * @param scale The scale value used by this operation.
         * @return The draw menu tile value.
         */
        DrawMenuTile(view, assets, frame, offsetX + 50.0f * scale,
                     offsetY + (rowY - 4.0f) * scale, scale);
    if (HasMenuTile(assets, reverseFrame))
        /**
         * @brief Draws menu tile using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param reverseFrame The reverse frame value used by this operation.
         * @param scale The scale value used by this operation.
         * @param scale The scale value used by this operation.
         * @param scale The scale value used by this operation.
         * @return The draw menu tile value.
         */
        DrawMenuTile(view, assets, reverseFrame, offsetX + 270.0f * scale,
                     offsetY + (rowY - 4.0f) * scale, scale);
}

/**
 * @brief Draws menu slider using the supplied position and size.
 * @param view The view value used by this operation.
 * @param assets The assets value used by this operation.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @param scale The scale value used by this operation.
 * @param value Value to set or check.
 * @param minimum The minimum value used by this operation.
 * @param maximum The maximum value used by this operation.
 */
void DrawMenuSlider(BuildGameView &view, BuildAssetManager *assets,
                    float x, float y, float scale, double value,
                    double minimum, double maximum)
{
    if (!HasMenuTile(assets, SliderBarTile) ||
        /**
         * @brief Handles has menu tile for this part of Duke3D.
         * @param assets The assets value used by this operation.
         * @param SliderKnobTile The slider knob tile value used by this operation.
         * @return The has menu tile value.
         */
        !HasMenuTile(assets, SliderKnobTile) || maximum <= minimum)
        return;

    const double normalized = std::clamp((value - minimum) / (maximum - minimum),
                                         0.0, 1.0);
    const float sliderOffset = static_cast<float>(std::lround(normalized * 63.0));
    /**
     * @brief Draws menu tile using the supplied position and size.
     * @param view The view value used by this operation.
     * @param assets The assets value used by this operation.
     * @param SliderBarTile The slider bar tile value used by this operation.
     * @param scale The scale value used by this operation.
     * @param scale The scale value used by this operation.
     * @param scale The scale value used by this operation.
     * @return The draw menu tile value.
     */
    DrawMenuTile(view, assets, SliderBarTile, x + 22.0f * scale,
                 y - 5.0f * scale, scale);
    /**
     * @brief Draws menu tile using the supplied position and size.
     * @param view The view value used by this operation.
     * @param assets The assets value used by this operation.
     * @param SliderKnobTile The slider knob tile value used by this operation.
     * @param scale The scale value used by this operation.
     * @param scale The scale value used by this operation.
     * @param scale The scale value used by this operation.
     * @return The draw menu tile value.
     */
    DrawMenuTile(view, assets, SliderKnobTile, x + (sliderOffset + 1.0f) * scale,
                 y - 1.0f * scale, scale);
}
}

void Duke3DMenuSystem::SetSharewareEdition(bool shareware) noexcept
{
    sharewareEdition_ = shareware;
    orderPage_ = 0;
}

void Duke3DMenuSystem::SetEpisodes(
    std::vector<std::pair<std::string, std::string>> episodes)
{
    episodes_ = std::move(episodes);
    if (episodes_.empty())
        /**
         * @brief Handles push_back for this part of Duke3D.
         * @return The push_back value.
         */
        episodes_.push_back({ "Episode 1", "E1L1.MAP" });
    selectedEpisode_ = std::min(selectedEpisode_, episodes_.size() - 1);
}

void Duke3DMenuSystem::OpenMain(bool hasGame) noexcept
{
    hasGame_ = hasGame;
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    loadingTitle_.clear();
    loadingShowGenericText_ = false;
    screen_ = Screen::Main;
    parentScreen_ = Screen::Main;
    selection_ = 0;
    orderPage_ = 0;
}

void Duke3DMenuSystem::OpenLoading(std::string title, bool showGenericText)
{
    introActive_ = false;
    loadingTitle_ = std::move(title);
    loadingShowGenericText_ = showGenericText;
    screen_ = Screen::Loading;
    selection_ = 0;
}

void Duke3DMenuSystem::OpenPause() noexcept
{
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    loadingTitle_.clear();
    loadingShowGenericText_ = false;
    hasGame_ = true;
    screen_ = Screen::Pause;
    parentScreen_ = Screen::Pause;
    selection_ = 0;
}

void Duke3DMenuSystem::StartIntro() noexcept
{
    introActive_ = true;
    introElapsedSeconds_ = 0.0;
    pendingEvents_ = IntroDrealmsPalette;
}

void Duke3DMenuSystem::SetParentalLockState(bool locked, bool passwordConfigured) noexcept
{
    parentalLocked_ = locked;
    parentalPasswordConfigured_ = passwordConfigured;
}

/**
 * @brief Returns the current password input.
 * @return The get password input value.
 */
const std::string &Duke3DMenuSystem::GetPasswordInput() const noexcept
{
    return passwordInput_;
}

void Duke3DMenuSystem::FinishPasswordEntry() noexcept
{
    if (screen_ != Screen::ParentalPassword) return;
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    passwordInput_.clear();
    screen_ = Screen::ParentalLock;
    selection_ = 0;
}

void Duke3DMenuSystem::Update(double deltaSeconds) noexcept
{
    if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0) return;
    animationTimeSeconds_ += deltaSeconds;
    if (!introActive_) return;

    const double previousTime = introElapsedSeconds_;
    introElapsedSeconds_ += deltaSeconds;
    const double firstExplosion = RealmsIntroDuration + 121.0 / 120.0;
    const double secondExplosion = RealmsIntroDuration + 221.0 / 120.0;
    const double flyBy = RealmsIntroDuration + 280.0 / 120.0;
    const double finalExplosion = RealmsIntroDuration + 395.0 / 120.0;

    if (previousTime < RealmsIntroDuration &&
        introElapsedSeconds_ >= RealmsIntroDuration)
        pendingEvents_ |= IntroTitlePalette;
    if (previousTime < firstExplosion && introElapsedSeconds_ >= firstExplosion)
        pendingEvents_ |= IntroExplosionFirstSound;
    if (previousTime < secondExplosion && introElapsedSeconds_ >= secondExplosion)
        pendingEvents_ |= IntroExplosionSecondSound;
    if (previousTime < flyBy && introElapsedSeconds_ >= flyBy)
        pendingEvents_ |= IntroFlyBySound;
    if (previousTime < finalExplosion && introElapsedSeconds_ >= finalExplosion)
        pendingEvents_ |= IntroExplosionFinalSound;

    if (introElapsedSeconds_ >= IntroDuration)
    {
        introActive_ = false;
        pendingEvents_ |= IntroFinishSound | IntroRestorePalette;
    }
}

std::uint32_t Duke3DMenuSystem::ConsumeEvents() noexcept
{
    const std::uint32_t events = pendingEvents_;
    pendingEvents_ = NoEvent;
    return events;
}

std::uint8_t Duke3DMenuSystem::GetContentPage() const noexcept
{
    return orderPage_;
}

bool Duke3DMenuSystem::IsIntroActive() const noexcept
{
    return introActive_;
}

void Duke3DMenuSystem::Close() noexcept
{
    introActive_ = false;
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    passwordInput_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    loadingTitle_.clear();
    loadingShowGenericText_ = false;
    screen_ = Screen::Closed;
    selection_ = 0;
    pendingEvents_ = NoEvent;
}

bool Duke3DMenuSystem::IsOpen() const noexcept
{
    return screen_ != Screen::Closed;
}

Duke3DMenuSystem::Screen Duke3DMenuSystem::GetScreen() const noexcept
{
    return screen_;
}

std::string Duke3DMenuSystem::GetSelectedEpisodeMap() const
{
    if (episodes_.empty()) return "E1L1.MAP";
    const std::size_t index = std::min(selectedEpisode_, episodes_.size() - 1);
    return episodes_[index].second;
}

std::uint32_t Duke3DMenuSystem::GetSelectedSlot() const noexcept
{
    return std::clamp(selectedSlot_, 1u, 8u);
}

std::uint8_t Duke3DMenuSystem::GetSelectedDifficulty() const noexcept
{
    return std::min<std::uint8_t>(selectedDifficulty_, 3);
}

std::size_t Duke3DMenuSystem::GetSelection() const noexcept
{
    return selection_;
}

std::size_t Duke3DMenuSystem::GetItemCount() const noexcept
{
    switch (screen_)
    {
    case Screen::Main: return 6;
    case Screen::Pause: return 7;
    case Screen::Loading:
    case Screen::HowToOrder: return 0;
    case Screen::Episode: return std::max<std::size_t>(1, episodes_.size());
    case Screen::Difficulty: return 4;
    case Screen::LoadGame:
    case Screen::SaveGame: return 8;
    case Screen::Options: return 10;
    case Screen::Sounds: return 7;
    case Screen::ParentalLock: return 2;
    case Screen::ParentalPassword: return 0;
    case Screen::Help:
    case Screen::Credits: return 0;
    case Screen::ConfirmQuit: return 2;
    case Screen::Closed:
    default: return 0;
    }
}

void Duke3DMenuSystem::MoveSelection(int direction) noexcept
{
    const std::size_t count = GetItemCount();
    if (count == 0) return;
    if (direction < 0)
        selection_ = selection_ == 0 ? count - 1 : selection_ - 1;
    else
        selection_ = (selection_ + 1) % count;

    if (screen_ == Screen::Episode) selectedEpisode_ = selection_;
    if (screen_ == Screen::Difficulty) selectedDifficulty_ = static_cast<std::uint8_t>(selection_);
    if (screen_ == Screen::LoadGame || screen_ == Screen::SaveGame)
        selectedSlot_ = static_cast<std::uint32_t>(selection_ + 1);
}

void Duke3DMenuSystem::GoBack() noexcept
{
    if (screen_ == Screen::Pause || screen_ == Screen::Loading)
        return;

    if (screen_ == Screen::Main)
        return;

    if (screen_ == Screen::Difficulty)
    {
        screen_ = Screen::Episode;
        selection_ = selectedEpisode_;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param screen_ The screen_ value used by this operation.
     * @return The if value.
     */
    } else if (screen_ == Screen::Episode)
    {
        screen_ = hasGame_ ? Screen::Pause : Screen::Main;
        selection_ = 0;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param screen_ The screen_ value used by this operation.
     * @return The if value.
     */
    } else if (screen_ == Screen::ParentalPassword)
    {
        /**
         * @brief Handles clear for this part of Duke3D.
         * @return The clear value.
         */
        passwordInput_.clear();
        screen_ = Screen::ParentalLock;
        selection_ = 0;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param screen_ The screen_ value used by this operation.
     * @return The if value.
     */
    } else if (screen_ == Screen::Sounds || screen_ == Screen::ParentalLock)
    {
        screen_ = parentScreen_;
        selection_ = 0;
        if (screen_ == Screen::Options)
            parentScreen_ = optionsParentScreen_;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param screen_ The screen_ value used by this operation.
     * @return The if value.
     */
    } else if (screen_ == Screen::Options || screen_ == Screen::Help ||
               screen_ == Screen::Credits || screen_ == Screen::HowToOrder ||
               screen_ == Screen::LoadGame || screen_ == Screen::SaveGame)
    {
        screen_ = parentScreen_;
        selection_ = 0;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param screen_ The screen_ value used by this operation.
     * @return The if value.
     */
    } else if (screen_ == Screen::ConfirmQuit)
    {
        screen_ = parentScreen_;
        selection_ = 0;
    }
}

Duke3DMenuSystem::Action Duke3DMenuSystem::Activate() noexcept
{
    switch (screen_)
    {
    case Screen::Main:
        switch (selection_)
        {
        case 0:
            screen_ = Screen::Episode;
            selection_ = selectedEpisode_;
            return Action::None;
        case 1:
            parentScreen_ = Screen::Main;
            optionsParentScreen_ = Screen::Main;
            screen_ = Screen::Options;
            selection_ = 0;
            return Action::None;
        case 2:
            parentScreen_ = Screen::Main;
            screen_ = Screen::LoadGame;
            selection_ = 0;
            selectedSlot_ = 1;
            return Action::None;
        case 3:
            parentScreen_ = Screen::Main;
            selection_ = 0;
            if (sharewareEdition_)
            {
                screen_ = Screen::HowToOrder;
                orderPage_ = 0;
            } else
            {
                screen_ = Screen::Help;
                orderPage_ = 0;
            }
            return Action::None;
        case 4:
            parentScreen_ = Screen::Main;
            screen_ = Screen::Credits;
            selection_ = 0;
            orderPage_ = 0;
            return Action::None;
        case 5:
            parentScreen_ = Screen::Main;
            screen_ = Screen::ConfirmQuit;
            selection_ = 1;
            return Action::None;
        default: return Action::None;
        }
    case Screen::Pause:
        switch (selection_)
        {
        case 0:
            parentScreen_ = Screen::Pause;
            screen_ = Screen::Episode;
            selection_ = selectedEpisode_;
            return Action::None;
        case 1:
            parentScreen_ = Screen::Pause;
            screen_ = Screen::SaveGame;
            selection_ = 0;
            selectedSlot_ = 1;
            return Action::None;
        case 2:
            parentScreen_ = Screen::Pause;
            screen_ = Screen::LoadGame;
            selection_ = 0;
            selectedSlot_ = 1;
            return Action::None;
        case 3:
            parentScreen_ = Screen::Pause;
            optionsParentScreen_ = Screen::Pause;
            screen_ = Screen::Options;
            selection_ = 0;
            return Action::None;
        case 4:
            parentScreen_ = Screen::Pause;
            selection_ = 0;
            if (sharewareEdition_)
            {
                screen_ = Screen::HowToOrder;
                orderPage_ = 0;
            } else
            {
                screen_ = Screen::Help;
                orderPage_ = 0;
            }
            return Action::None;
        case 5: return Action::ReturnToMainMenu;
        case 6:
            parentScreen_ = Screen::Pause;
            screen_ = Screen::ConfirmQuit;
            selection_ = 1;
            return Action::None;
        default: return Action::None;
        }
    case Screen::Episode:
        selectedEpisode_ = std::min(selection_, episodes_.empty() ? 0u : episodes_.size() - 1);
        screen_ = Screen::Difficulty;
        selection_ = selectedDifficulty_;
        return Action::None;
    case Screen::Difficulty:
        selectedDifficulty_ = static_cast<std::uint8_t>(std::min<std::size_t>(selection_, 3));
        switch (selectedDifficulty_)
        {
        case 0: pendingEvents_ |= SkillVoiceEasy; break;
        case 1: pendingEvents_ |= SkillVoiceMedium; break;
        case 2: pendingEvents_ |= SkillVoiceHard; break;
        case 3: pendingEvents_ |= SkillVoiceImpossible; break;
        }
        return Action::StartNewGame;
    case Screen::LoadGame:
        selectedSlot_ = static_cast<std::uint32_t>(selection_ + 1);
        return Action::LoadSlot;
    case Screen::SaveGame:
        selectedSlot_ = static_cast<std::uint32_t>(selection_ + 1);
        return Action::SaveSlot;
    case Screen::Options:
        switch (selection_)
        {
        case 0: return Action::ToggleDetail;
        case 1: return Action::ToggleShadows;
        case 2: return Action::CycleScreenTilting;
        case 3:
        case 4:
        case 5:
            return Action::None;
        case 6: return Action::ToggleInvertMouse;
        case 7:
            parentScreen_ = Screen::Options;
            screen_ = Screen::Sounds;
            selection_ = 0;
            return Action::None;
        case 8:
            parentScreen_ = Screen::Options;
            screen_ = Screen::ParentalLock;
            selection_ = 0;
            return Action::None;
        case 9: return Action::ToggleRecording;
        default: return Action::None;
        }
    case Screen::Sounds:
        switch (selection_)
        {
        case 0: return Action::ToggleSound;
        case 1: return Action::ToggleMusic;
        case 2:
        case 3:
            return Action::None;
        case 4: return Action::ToggleDukeTalk;
        case 5: return Action::ToggleAmbience;
        case 6: return Action::ToggleReverseStereo;
        default: return Action::None;
        }
    case Screen::ParentalLock:
        if (selection_ == 0 && parentalLocked_ && parentalPasswordConfigured_)
        {
            /**
             * @brief Handles clear for this part of Duke3D.
             * @return The clear value.
             */
            passwordInput_.clear();
            screen_ = Screen::ParentalPassword;
            return Action::None;
        }
        if (selection_ == 1)
        {
            /**
             * @brief Handles clear for this part of Duke3D.
             * @return The clear value.
             */
            passwordInput_.clear();
            screen_ = Screen::ParentalPassword;
            return Action::None;
        }
        return Action::ToggleParentalLock;
    case Screen::ParentalPassword:
        return Action::SubmitParentalPassword;
    case Screen::Loading:
    case Screen::HowToOrder:
        return Action::None;
    case Screen::Help:
        /**
         * @brief Handles go back for this part of Duke3D.
         * @return The go back value.
         */
        GoBack();
        return Action::None;
    case Screen::Credits:
        /**
         * @brief Handles go back for this part of Duke3D.
         * @return The go back value.
         */
        GoBack();
        return Action::None;
    case Screen::ConfirmQuit:
        if (selection_ == 0) return Action::Quit;
        screen_ = parentScreen_;
        selection_ = 0;
        return Action::None;
    case Screen::Closed:
    default:
        return Action::None;
    }
}

Duke3DMenuSystem::Action Duke3DMenuSystem::HandleInput(
    const BuildInputEvent &event) noexcept
{
    if (!IsOpen()) return Action::None;
    if (screen_ == Screen::Loading) return Action::None;

    if (introActive_)
    {
        if ((event.type == BuildInputEventType::KeyDown && !event.repeat) ||
            event.type == BuildInputEventType::MouseButtonDown)
        {
            introActive_ = false;
            pendingEvents_ |= IntroFinishSound | IntroRestorePalette;
        }
        return Action::None;
    }

    if (screen_ == Screen::ParentalPassword)
    {
        if (event.type == BuildInputEventType::TextInput)
        {
            for (const char character : event.text)
            {
                const unsigned char value = static_cast<unsigned char>(character);
                if (character == '\0') break;
                if (value >= 33u && value <= 126u && value != '#' &&
                    /**
                     * @brief Handles size for this part of Duke3D.
                     * @return The size value.
                     */
                    passwordInput_.size() < 19)
                    /**
                     * @brief Handles push_back for this part of Duke3D.
                     * @param character The character value used by this operation.
                     * @return The push_back value.
                     */
                    passwordInput_.push_back(character);
            }
            return Action::None;
        }
        if (event.type != BuildInputEventType::KeyDown || event.repeat)
            return Action::None;
        if (event.key == BuildKey::Escape)
        {
            pendingEvents_ |= MenuBackSound;
            /**
             * @brief Handles go back for this part of Duke3D.
             * @return The go back value.
             */
            GoBack();
        /**
         * @brief Handles if for this part of Duke3D.
         * @param key The key value used by this operation.
         * @return The if value.
         */
        } else if (event.key == BuildKey::Backspace)
        {
            if (!passwordInput_.empty()) passwordInput_.pop_back();
            pendingEvents_ |= MenuMoveSound;
        /**
         * @brief Handles if for this part of Duke3D.
         * @param key The key value used by this operation.
         * @return The if value.
         */
        } else if (event.key == BuildKey::Enter || event.key == BuildKey::KeypadEnter)
        {
            pendingEvents_ |= MenuConfirmSound;
            return Action::SubmitParentalPassword;
        }
        return Action::None;
    }

    if (event.type != BuildInputEventType::KeyDown &&
        event.type != BuildInputEventType::MouseButtonDown)
        return Action::None;
    if (event.type == BuildInputEventType::KeyDown && event.repeat)
        return Action::None;

    if (event.type == BuildInputEventType::KeyDown)
    {
        Action sliderAction = Action::None;
        if (screen_ == Screen::Options)
        {
            if (selection_ == 3)
                sliderAction = event.key == BuildKey::Left ? Action::ScreenSizeDown :
                    (event.key == BuildKey::Right ? Action::ScreenSizeUp : Action::None);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param selection_ The selection_ value used by this operation.
             * @return The if value.
             */
            else if (selection_ == 4)
                sliderAction = event.key == BuildKey::Left ? Action::BrightnessDown :
                    (event.key == BuildKey::Right ? Action::BrightnessUp : Action::None);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param selection_ The selection_ value used by this operation.
             * @return The if value.
             */
            else if (selection_ == 5)
                sliderAction = event.key == BuildKey::Left ? Action::SensitivityDown :
                    (event.key == BuildKey::Right ? Action::SensitivityUp : Action::None);
        /**
         * @brief Handles if for this part of Duke3D.
         * @param screen_ The screen_ value used by this operation.
         * @return The if value.
         */
        } else if (screen_ == Screen::Sounds)
        {
            if (selection_ == 2)
                sliderAction = event.key == BuildKey::Left ? Action::SoundVolumeDown :
                    (event.key == BuildKey::Right ? Action::SoundVolumeUp : Action::None);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param selection_ The selection_ value used by this operation.
             * @return The if value.
             */
            else if (selection_ == 3)
                sliderAction = event.key == BuildKey::Left ? Action::MusicVolumeDown :
                    (event.key == BuildKey::Right ? Action::MusicVolumeUp : Action::None);
        }

        if (sliderAction != Action::None)
        {
            pendingEvents_ |= MenuMoveSound;
            return sliderAction;
        }
    }

    if (screen_ == Screen::HowToOrder || screen_ == Screen::Help ||
        screen_ == Screen::Credits)
    {
        const std::uint8_t pageCount = screen_ == Screen::HowToOrder
            ? OrderingPageCount : (screen_ == Screen::Help ? HelpPageCount : CreditsPageCount);
        if (event.type == BuildInputEventType::KeyDown)
        {
            if (event.key == BuildKey::Escape)
            {
                /**
                 * @brief Handles go back for this part of Duke3D.
                 * @return The go back value.
                 */
                GoBack();
                pendingEvents_ |= MenuBackSound;
                return Action::None;
            }
            if (event.key == BuildKey::Up)
            {
                orderPage_ = static_cast<std::uint8_t>(
                    (orderPage_ + pageCount - 1u) % pageCount);
                pendingEvents_ |= MenuMoveSound;
                return Action::None;
            }
            if (event.key == BuildKey::Down || event.key == BuildKey::Enter ||
                event.key == BuildKey::KeypadEnter || event.key == BuildKey::Space)
            {
                orderPage_ = static_cast<std::uint8_t>((orderPage_ + 1u) % pageCount);
                pendingEvents_ |= MenuMoveSound;
                return Action::None;
            }
        /**
         * @brief Handles if for this part of Duke3D.
         * @param mouseButton The mouse button value used by this operation.
         * @return The if value.
         */
        } else if (event.mouseButton == 1)
        {
            orderPage_ = static_cast<std::uint8_t>((orderPage_ + 1u) % pageCount);
            pendingEvents_ |= MenuMoveSound;
        }
        return Action::None;
    }

    if (event.type == BuildInputEventType::KeyDown)
    {
        if (event.key == BuildKey::Escape ||
            (screen_ == Screen::Pause && event.key == BuildKey::P))
        {
            pendingEvents_ |= MenuBackSound;
            if (screen_ == Screen::Pause) return Action::Resume;
            /**
             * @brief Handles go back for this part of Duke3D.
             * @return The go back value.
             */
            GoBack();
            return Action::None;
        }
        if (event.key == BuildKey::Up)
        {
            const std::size_t previousSelection = selection_;
            /**
             * @brief Handles move selection for this part of Duke3D.
             * @return The move selection value.
             */
            MoveSelection(-1);
            if (selection_ != previousSelection)
                pendingEvents_ |= MenuMoveSound;
            return Action::None;
        }
        if (event.key == BuildKey::Down)
        {
            const std::size_t previousSelection = selection_;
            /**
             * @brief Handles move selection for this part of Duke3D.
             * @return The move selection value.
             */
            MoveSelection(1);
            if (selection_ != previousSelection)
                pendingEvents_ |= MenuMoveSound;
            return Action::None;
        }
        if (event.key == BuildKey::Home)
        {
            const std::size_t previousSelection = selection_;
            selection_ = 0;
            if (screen_ == Screen::Episode) selectedEpisode_ = 0;
            if (screen_ == Screen::Difficulty) selectedDifficulty_ = 0;
            if (screen_ == Screen::LoadGame || screen_ == Screen::SaveGame)
                selectedSlot_ = 1;
            if (selection_ != previousSelection)
                pendingEvents_ |= MenuMoveSound;
            return Action::None;
        }
        if (event.key == BuildKey::End)
        {
            const std::size_t previousSelection = selection_;
            selection_ = GetItemCount() == 0 ? 0 : GetItemCount() - 1;
            if (screen_ == Screen::Episode) selectedEpisode_ = selection_;
            if (screen_ == Screen::Difficulty)
                selectedDifficulty_ = static_cast<std::uint8_t>(selection_);
            if (screen_ == Screen::LoadGame || screen_ == Screen::SaveGame)
                selectedSlot_ = static_cast<std::uint32_t>(selection_ + 1);
            if (selection_ != previousSelection)
                pendingEvents_ |= MenuMoveSound;
            return Action::None;
        }
        if (event.key != BuildKey::Enter && event.key != BuildKey::KeypadEnter &&
            event.key != BuildKey::Space)
            return Action::None;
    /**
     * @brief Handles if for this part of Duke3D.
     * @return The if value.
     */
    } else if (event.mouseButton != 1)
        return Action::None;

    if (screen_ != Screen::Difficulty &&
        !(screen_ == Screen::Options && selection_ >= 3 && selection_ <= 5) &&
        !(screen_ == Screen::Sounds && (selection_ == 2 || selection_ == 3)))
        pendingEvents_ |= MenuConfirmSound;
    return Activate();
}

std::string Duke3DMenuSystem::GetItemLabel(
    std::size_t index, const Duke3DSettings &settings) const
{
    static const std::array<const char *, 6> mainItems = {
        "NEW GAME", "OPTIONS", "LOAD GAME", "HOW TO ORDER", "CREDITS", "QUIT"
    };
    static const std::array<const char *, 7> pauseItems = {
        "NEW GAME", "SAVE GAME", "LOAD GAME", "OPTIONS",
        "HOW TO ORDER", "QUIT TO TITLE", "QUIT GAME"
    };
    static const std::array<const char *, 4> skillItems = {
        "PIECE OF CAKE", "LET'S ROCK", "COME GET SOME", "DAMN I'M GOOD"
    };
    static const std::array<const char *, 2> quitItems = { "YES, QUIT", "NO, GO BACK" };

    switch (screen_)
    {
    case Screen::Main:
        if (index >= mainItems.size()) return {};
        if (index == 3 && !sharewareEdition_) return "HELP";
        return mainItems[index];
    case Screen::Pause:
        if (index >= pauseItems.size()) return {};
        if (index == 4 && !sharewareEdition_) return "HELP";
        return pauseItems[index];
    case Screen::Episode:
        return index < episodes_.size() ? episodes_[index].first : "EPISODE";
    case Screen::Difficulty:
        return index < skillItems.size() ? skillItems[index] : std::string{};
    case Screen::LoadGame:
    case Screen::SaveGame:
        return "SLOT " + std::to_string(index + 1);
    case Screen::Options:
    {
        static const char *labels[] = {
            "DETAIL", "SHADOWS", "SCREEN TILTING", "SCREEN SIZE",
            "BRIGHTNESS", "MOUSE SENSITIVITY", "MOUSE AIMING FLIP",
            "SOUNDS", "PARENTAL LOCK", "RECORD"
        };
        if (index >= std::size(labels)) return {};
        if (index == 9)
        {
            if (!hasGame_ && settings.recordingDemo) return "RECORD NEXT LEVEL";
            if (hasGame_ && settings.recordingDemo) return "STOP RECORDING";
        }
        return labels[index];
    }
    case Screen::Sounds:
    {
        static const char *labels[] = {
            "SOUND", "MUSIC", "SOUND VOLUME", "MUSIC VOLUME",
            "DUKE TALK", "AMBIENCE", "FLIP STEREO"
        };
        return index < std::size(labels) ? labels[index] : std::string{};
    }
    case Screen::ParentalLock:
        if (index == 0) return "ADULT MODE";
        if (index == 1) return "ENTER PASSWORD";
        return {};
    case Screen::ParentalPassword:
        return {};
    case Screen::ConfirmQuit:
        return index < quitItems.size() ? quitItems[index] : std::string{};
    case Screen::Help: return "BACK";
    case Screen::Loading:
    case Screen::HowToOrder: return {};
    case Screen::Credits:
        return "BACK";
    case Screen::Closed:
    default:
        return {};
    }
}

void Duke3DMenuSystem::RenderIntro(BuildGameView &view, BuildAssetManager *assets,
                                   std::uint32_t width, std::uint32_t height) const
{
    if (!assets || width == 0 || height == 0) return;

    const float scale = std::min(static_cast<float>(width) / MenuWidth,
                                 static_cast<float>(height) / MenuHeight);
    const float offsetX = (static_cast<float>(width) - MenuWidth * scale) * 0.5f;
    const float offsetY = (static_cast<float>(height) - MenuHeight * scale) * 0.5f;
    const float centerX = offsetX + 160.0f * scale;
    const float centerY = offsetY + 100.0f * scale;

    // The shareware executable omits the VOLUMEALL-only logo.anm movie. Its
    // original intro is the DREALMS card followed by the timed BETASCREEN logo reveal.
    if (introElapsedSeconds_ < RealmsIntroDuration)
    {
        double shade = 0.0;
        const double fadeDuration = 0.45;
        if (introElapsedSeconds_ < fadeDuration)
            shade = (1.0 - introElapsedSeconds_ / fadeDuration) * 127.0;
        /**
         * @brief Handles if for this part of Duke3D.
         * @param fadeDuration The fade duration value used by this operation.
         * @return The if value.
         */
        else if (introElapsedSeconds_ > RealmsIntroDuration - fadeDuration)
            shade = ((introElapsedSeconds_ - (RealmsIntroDuration - fadeDuration)) /
                     fadeDuration) * 127.0;
        /**
         * @brief Draws menu tile using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param RealmsIntroTile The realms intro tile value used by this operation.
         * @param centerX The center x value used by this operation.
         * @param centerY The center y value used by this operation.
         * @param scale The scale value used by this operation.
         * @param f The f value used by this operation.
         * @return The draw menu tile value.
         */
        DrawMenuTile(view, assets, RealmsIntroTile, centerX, centerY, scale,
                     0.0f, static_cast<std::int8_t>(std::clamp(
                         static_cast<int>(std::lround(shade)), 0, 127)));
        return;
    }

    const double titleTime = introElapsedSeconds_ - RealmsIntroDuration;
    const double fadeDuration = 0.40;
    const std::int8_t titleShade = static_cast<std::int8_t>(std::clamp(
        static_cast<int>(std::lround(
            titleTime < fadeDuration ? (1.0 - titleTime / fadeDuration) * 127.0 : 0.0)),
        0, 127));
    /**
     * @brief Draws menu tile using the supplied position and size.
     * @param view The view value used by this operation.
     * @param assets The assets value used by this operation.
     * @param BetaIntroTile The beta intro tile value used by this operation.
     * @param centerX The center x value used by this operation.
     * @param centerY The center y value used by this operation.
     * @param scale The scale value used by this operation.
     * @param f The f value used by this operation.
     * @param titleShade The title shade value used by this operation.
     * @return The draw menu tile value.
     */
    DrawMenuTile(view, assets, BetaIntroTile, centerX, centerY, scale,
                 0.0f, titleShade);

    if (titleTime >= 1.0)
    {
        const float progress = static_cast<float>(std::clamp(
            (titleTime - 1.0) / 0.5, 0.0, 1.0));
        const float titleScale = FullTitleScale * progress;
        if (titleScale > 0.0f)
            /**
             * @brief Draws menu tile using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param DukeTitleTile The duke title tile value used by this operation.
             * @param scale The scale value used by this operation.
             * @param scale The scale value used by this operation.
             * @param titleScale The title scale value used by this operation.
             * @param f The f value used by this operation.
             * @param titleShade The title shade value used by this operation.
             * @return The draw menu tile value.
             */
            DrawMenuTile(view, assets, DukeTitleTile,
                offsetX + 160.0f * scale, offsetY + 104.0f * scale,
                scale * titleScale, 0.0f, titleShade);
    }

    if (titleTime >= 220.0 / 120.0)
    {
        const float progress = static_cast<float>(std::clamp(
            (titleTime - (220.0 / 120.0)) / 0.25, 0.0, 1.0));
        const float titleScale = FullTitleScale * progress;
        if (titleScale > 0.0f)
            /**
             * @brief Draws menu tile using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param ThreeDeeTitleTile The three dee title tile value used by this operation.
             * @param scale The scale value used by this operation.
             * @param scale The scale value used by this operation.
             * @param titleScale The title scale value used by this operation.
             * @param f The f value used by this operation.
             * @param titleShade The title shade value used by this operation.
             * @return The draw menu tile value.
             */
            DrawMenuTile(view, assets, ThreeDeeTitleTile,
                offsetX + 160.0f * scale, offsetY + 129.0f * scale,
                scale * titleScale, 0.0f, titleShade);
    }

    if (titleTime >= 280.0 / 120.0 && HasMenuTile(assets, PlutoTitleTile))
    {
        const double animationProgress = std::clamp(
            (titleTime - (280.0 / 120.0)) / (115.0 / 120.0), 0.0, 1.0);
        const float titleScale = static_cast<float>(
            8.125 - (8.125 - FullTitleScale) * animationProgress);
        /**
         * @brief Draws menu tile using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param PlutoTitleTile The pluto title tile value used by this operation.
         * @param scale The scale value used by this operation.
         * @param scale The scale value used by this operation.
         * @param titleScale The title scale value used by this operation.
         * @param f The f value used by this operation.
         * @param titleShade The title shade value used by this operation.
         * @return The draw menu tile value.
         */
        DrawMenuTile(view, assets, PlutoTitleTile,
            offsetX + 160.0f * scale, offsetY + 151.0f * scale,
            scale * titleScale, 0.0f, titleShade);
    }
}

void Duke3DMenuSystem::Render(BuildGameView &view, BuildAssetManager *assets,
                              std::uint32_t width, std::uint32_t height,
                              const Duke3DSettings &settings,
                              const std::string &message) const
{
    if (!IsOpen() || width == 0 || height == 0) return;

    if (introActive_)
    {
        /**
         * @brief Handles render intro for this part of Duke3D.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param width Width in pixels.
         * @param height Height in pixels.
         * @return The render intro value.
         */
        RenderIntro(view, assets, width, height);
        return;
    }

    const float scale = std::min(static_cast<float>(width) / MenuWidth,
                                 static_cast<float>(height) / MenuHeight);
    const float offsetX = (static_cast<float>(width) - MenuWidth * scale) * 0.5f;
    const float offsetY = (static_cast<float>(height) - MenuHeight * scale) * 0.5f;
    const auto x = [offsetX, scale](float value) { return offsetX + value * scale; };
    const auto y = [offsetY, scale](float value) { return offsetY + value * scale; };
    const float centerX = x(160.0f);

    if (screen_ == Screen::ParentalPassword)
    {
        if (!hasGame_)
            /**
             * @brief Draws full screen menu tile using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param MenuScreenTile The menu screen tile value used by this operation.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The draw full screen menu tile value.
             */
            DrawFullScreenMenuTile(view, assets, MenuScreenTile, width, height);
        /**
         * @brief Draws menu tile using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param MenuBarTile The menu bar tile value used by this operation.
         * @param centerX The center x value used by this operation.
         * @param scale The scale value used by this operation.
         * @return The draw menu tile value.
         */
        DrawMenuTile(view, assets, MenuBarTile, centerX, y(19.0f), scale);
        /**
         * @brief Draws duke big text using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param centerX The center x value used by this operation.
         * @param scale The scale value used by this operation.
         * @return The draw duke big text value.
         */
        DrawDukeBigText(view, assets, centerX, y(43.0f), "ADULT MODE", scale);
        const std::string prompt = parentalLocked_ && parentalPasswordConfigured_
            ? "ENTER PASSWORD" : "SET PASSWORD";
        /**
         * @brief Draws duke mini text using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param centerX The center x value used by this operation.
         * @param prompt The prompt value used by this operation.
         * @param f The f value used by this operation.
         * @param true The true value used by this operation.
         * @return The draw duke mini text value.
         */
        DrawDukeMiniText(view, assets, centerX, y(78.0f), prompt, scale * 1.8f, true);
        /**
         * @brief Draws duke mini text using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param centerX The center x value used by this operation.
         * @param f The f value used by this operation.
         * @param true The true value used by this operation.
         * @return The draw duke mini text value.
         */
        DrawDukeMiniText(view, assets, centerX, y(108.0f),
                         std::string(passwordInput_.size(), '*'), scale * 2.0f, true);
        /**
         * @brief Draws duke mini text using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param centerX The center x value used by this operation.
         * @param f The f value used by this operation.
         * @param true The true value used by this operation.
         * @return The draw duke mini text value.
         */
        DrawDukeMiniText(view, assets, centerX, y(150.0f),
                         "ENTER TO ACCEPT  ESC TO CANCEL", scale * 1.05f, true);
        if (!message.empty())
            /**
             * @brief Draws duke mini text using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param message Text to show to the player.
             * @param f The f value used by this operation.
             * @return The draw duke mini text value.
             */
            DrawDukeMiniText(view, assets, x(12.0f), y(184.0f),
                             message, scale * 1.1f);
        return;
    }

    if (screen_ == Screen::HowToOrder)
    {
        const std::uint32_t tile = OrderingFirstTile + orderPage_;
        if (HasMenuTile(assets, tile))
            /**
             * @brief Draws full screen menu tile using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param tile ART tile index to draw or inspect.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The draw full screen menu tile value.
             */
            DrawFullScreenMenuTile(view, assets, tile, width, height);
        return;
    }

    if (screen_ == Screen::Help)
    {
        const std::uint32_t tile = orderPage_ == 0
            ? HelpStoryTile : HelpControlsTile;
        if (HasMenuTile(assets, tile))
            /**
             * @brief Draws full screen menu tile using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param tile ART tile index to draw or inspect.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The draw full screen menu tile value.
             */
            DrawFullScreenMenuTile(view, assets, tile, width, height);
        return;
    }

    if (screen_ == Screen::Credits)
    {
        const std::uint32_t tile = CreditsFirstTile + orderPage_;
        if (HasMenuTile(assets, tile))
            /**
             * @brief Draws full screen menu tile using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param tile ART tile index to draw or inspect.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The draw full screen menu tile value.
             */
            DrawFullScreenMenuTile(view, assets, tile, width, height);
        return;
    }

    if (screen_ == Screen::Loading)
    {
        if (HasMenuTile(assets, LoadingScreenTile))
            /**
             * @brief Draws full screen menu tile using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param LoadingScreenTile The loading screen tile value used by this operation.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The draw full screen menu tile value.
             */
            DrawFullScreenMenuTile(view, assets, LoadingScreenTile, width, height);
        /**
         * @brief Handles if for this part of Duke3D.
         * @param sharewareEdition_ The shareware edition_ value used by this operation.
         * @return The if value.
         */
        else if (sharewareEdition_)
            /**
             * @brief Draws full screen menu tile using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param MenuScreenTile The menu screen tile value used by this operation.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The draw full screen menu tile value.
             */
            DrawFullScreenMenuTile(view, assets, MenuScreenTile, width, height);
        else
            /**
             * @brief Draws full screen menu tile using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param LoadingScreenTile The loading screen tile value used by this operation.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The draw full screen menu tile value.
             */
            DrawFullScreenMenuTile(view, assets, LoadingScreenTile, width, height);

        if (loadingShowGenericText_)
            /**
             * @brief Draws duke big text using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param centerX The center x value used by this operation.
             * @param scale The scale value used by this operation.
             * @return The draw duke big text value.
             */
            DrawDukeBigText(view, assets, centerX, y(105.0f), "LOADING...", scale);
        else
        {
            /**
             * @brief Draws duke big text using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param centerX The center x value used by this operation.
             * @param scale The scale value used by this operation.
             * @return The draw duke big text value.
             */
            DrawDukeBigText(view, assets, centerX, y(90.0f), "ENTERING", scale);
            /**
             * @brief Draws duke big text using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param centerX The center x value used by this operation.
             * @param loadingTitle_ The loading title_ value used by this operation.
             * @param scale The scale value used by this operation.
             * @return The draw duke big text value.
             */
            DrawDukeBigText(view, assets, centerX, y(116.0f), loadingTitle_, scale);
        }
        return;
    }

    if (screen_ == Screen::Main)
    {
        // Keep the menu layout inside its original 320x200 canvas, but let the
        // tiled title background extend beyond that canvas to cover the window.
        const BuildTile *background = assets
            /**
             * @brief Returns the current tile.
             * @param MainMenuBackgroundTile The main menu background tile value used by this operation.
             * @return The get tile value.
             */
            ? assets->GetTile(MainMenuBackgroundTile) : nullptr;
        if (background && background->width > 0 && background->height > 0 &&
            static_cast<std::uint64_t>(background->width) * background->height ==
                /**
                 * @brief Handles size for this part of Duke3D.
                 * @return The size value.
                 */
                background->pixels.size())
        {
            const float backgroundScale = std::max(
                static_cast<float>(width) / MenuWidth,
                static_cast<float>(height) / MenuHeight);
            const float backgroundLeft =
                (static_cast<float>(width) - MenuWidth * backgroundScale) * 0.5f;
            const float backgroundTop =
                (static_cast<float>(height) - MenuHeight * backgroundScale) * 0.5f;
            const float tileWidth = static_cast<float>(background->width);
            const float tileHeight = static_cast<float>(background->height);
            for (float tileY = 0.0f; tileY < MenuHeight; tileY += tileHeight)
            {
                for (float tileX = 0.0f; tileX < MenuWidth; tileX += tileWidth)
                {
                    /**
                     * @brief Draws rotated tile using the supplied position and size.
                     * @param MainMenuBackgroundTile The main menu background tile value used by this operation.
                     * @param backgroundScale The background scale value used by this operation.
                     * @param backgroundScale The background scale value used by this operation.
                     * @param backgroundScale The background scale value used by this operation.
                     * @param backgroundScale The background scale value used by this operation.
                     * @param f The f value used by this operation.
                     * @return The draw rotated tile value.
                     */
                    view.DrawRotatedTile(MainMenuBackgroundTile, 0, 8,
                        backgroundLeft + (tileX + tileWidth * 0.5f) * backgroundScale,
                        backgroundTop + (tileY + tileHeight * 0.5f) * backgroundScale,
                        tileWidth * backgroundScale, tileHeight * backgroundScale, 0.0f);
                }
            }
        /**
         * @brief Handles if for this part of Duke3D.
         * @return The if value.
         */
        } else if (HasMenuTile(assets, MenuScreenTile))
            /**
             * @brief Draws full screen menu tile using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param MenuScreenTile The menu screen tile value used by this operation.
             * @param width Width in pixels.
             * @param height Height in pixels.
             * @return The draw full screen menu tile value.
             */
            DrawFullScreenMenuTile(view, assets, MenuScreenTile, width, height);

        /**
         * @brief Draws menu tile using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param DukeLogoTile The duke logo tile value used by this operation.
         * @param centerX The center x value used by this operation.
         * @param scale The scale value used by this operation.
         * @return The draw menu tile value.
         */
        DrawMenuTile(view, assets, DukeLogoTile, centerX, y(28.0f), scale);
        if (HasMenuTile(assets, PlutoMenuTile))
        {
            const std::int8_t shade = static_cast<std::int8_t>(std::lround(
                std::sin(animationTimeSeconds_ * 2.0 * Pi * 0.9375) * 8.0));
            /**
             * @brief Draws menu tile using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param PlutoMenuTile The pluto menu tile value used by this operation.
             * @param scale The scale value used by this operation.
             * @param f The f value used by this operation.
             * @param shade The shade value used by this operation.
             * @return The draw menu tile value.
             */
            DrawMenuTile(view, assets, PlutoMenuTile, x(260.0f), y(36.0f),
                         scale, 0.0f, shade);
        }
    /**
     * @brief Handles if for this part of Duke3D.
     * @param screen_ The screen_ value used by this operation.
     * @return The if value.
     */
    } else if (screen_ == Screen::Pause)
    {
        // MENUES.C draws the in-game pause menu over the live game view.
        /**
         * @brief Draws menu tile using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param DukeLogoTile The duke logo tile value used by this operation.
         * @param centerX The center x value used by this operation.
         * @param scale The scale value used by this operation.
         * @return The draw menu tile value.
         */
        DrawMenuTile(view, assets, DukeLogoTile, centerX, y(32.0f), scale);
        if (HasMenuTile(assets, PlutoMenuTile))
        {
            const std::int8_t shade = static_cast<std::int8_t>(std::lround(
                std::sin(animationTimeSeconds_ * 2.0 * Pi * 0.9375) * 8.0));
            /**
             * @brief Draws menu tile using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param PlutoMenuTile The pluto menu tile value used by this operation.
             * @param scale The scale value used by this operation.
             * @param f The f value used by this operation.
             * @param shade The shade value used by this operation.
             * @return The draw menu tile value.
             */
            DrawMenuTile(view, assets, PlutoMenuTile, x(260.0f), y(36.0f),
                         scale, 0.0f, shade);
        }
    /**
     * @brief Handles if for this part of Duke3D.
     * @param screen_ The screen_ value used by this operation.
     * @return The if value.
     */
    } else if (screen_ == Screen::LoadGame || screen_ == Screen::SaveGame ||
               !hasGame_)
    {
        // At the title screen there is no live game view behind the menus.
        // Use the original metal panel as a readable backdrop in that case.
        /**
         * @brief Draws full screen menu tile using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param MenuScreenTile The menu screen tile value used by this operation.
         * @param width Width in pixels.
         * @param height Height in pixels.
         * @return The draw full screen menu tile value.
         */
        DrawFullScreenMenuTile(view, assets, MenuScreenTile, width, height);
        /**
         * @brief Draws menu tile using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param MenuBarTile The menu bar tile value used by this operation.
         * @param centerX The center x value used by this operation.
         * @param screen_ The screen_ value used by this operation.
         * @param scale The scale value used by this operation.
         * @return The draw menu tile value.
         */
        DrawMenuTile(view, assets, MenuBarTile, centerX,
                     /**
                      * @brief Handles y for this part of Duke3D.
                      * @param screen_ The screen_ value used by this operation.
                      * @return The y value.
                      */
                     y(screen_ == Screen::Options ? 10.0f : 19.0f), scale);
    } else
    {
        // During gameplay these pages are transparent overlays on the live view.
        /**
         * @brief Draws menu tile using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param MenuBarTile The menu bar tile value used by this operation.
         * @param centerX The center x value used by this operation.
         * @param screen_ The screen_ value used by this operation.
         * @param scale The scale value used by this operation.
         * @return The draw menu tile value.
         */
        DrawMenuTile(view, assets, MenuBarTile, centerX,
                     /**
                      * @brief Handles y for this part of Duke3D.
                      * @param screen_ The screen_ value used by this operation.
                      * @return The y value.
                      */
                     y(screen_ == Screen::Options ? 10.0f : 19.0f), scale);
    }

    std::string heading;
    switch (screen_)
    {
    case Screen::Main:
    case Screen::Pause:
        break;
    case Screen::Episode: heading = "SELECT AN EPISODE"; break;
    case Screen::Difficulty: heading = "SELECT SKILL"; break;
    case Screen::Loading: return;
    case Screen::LoadGame: heading = "LOAD GAME"; break;
    case Screen::SaveGame: heading = "SAVE GAME"; break;
    case Screen::Options: heading = "OPTIONS"; break;
    case Screen::Sounds: heading = "SOUNDS"; break;
    case Screen::ParentalLock: heading = "PARENTAL LOCK"; break;
    case Screen::ParentalPassword: return;
    case Screen::Help:
    case Screen::HowToOrder:
    case Screen::Credits:
        return;
    case Screen::ConfirmQuit: heading = "QUIT GAME?"; break;
    case Screen::Closed: return;
    }
    if (!heading.empty())
        /**
         * @brief Draws duke big text using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param centerX The center x value used by this operation.
         * @param screen_ The screen_ value used by this operation.
         * @param heading The heading value used by this operation.
         * @param scale The scale value used by this operation.
         * @return The draw duke big text value.
         */
        DrawDukeBigText(view, assets, centerX,
                        /**
                         * @brief Handles y for this part of Duke3D.
                         * @param screen_ The screen_ value used by this operation.
                         * @return The y value.
                         */
                        y(screen_ == Screen::Options ? 15.0f : 24.0f), heading, scale);

    const std::size_t count = GetItemCount();
    float firstY = 58.0f;
    float spacing = 15.0f;
    if (screen_ == Screen::Main || screen_ == Screen::Pause)
    {
        firstY = 67.0f;
        spacing = 16.0f;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param screen_ The screen_ value used by this operation.
     * @return The if value.
     */
    } else if (screen_ == Screen::Episode)
    {
        firstY = 60.0f;
        spacing = 20.0f;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param screen_ The screen_ value used by this operation.
     * @return The if value.
     */
    } else if (screen_ == Screen::Difficulty)
    {
        firstY = 70.0f;
        spacing = 19.0f;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param screen_ The screen_ value used by this operation.
     * @return The if value.
     */
    } else if (screen_ == Screen::Options)
    {
        firstY = 31.0f;
        spacing = 15.0f;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param screen_ The screen_ value used by this operation.
     * @return The if value.
     */
    } else if (screen_ == Screen::Sounds)
    {
        firstY = 50.0f;
        spacing = 16.0f;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param screen_ The screen_ value used by this operation.
     * @return The if value.
     */
    } else if (screen_ == Screen::ParentalLock)
    {
        firstY = 72.0f;
        spacing = 20.0f;
    }

    for (std::size_t index = 0; index < count; ++index)
    {
        const std::string label = GetItemLabel(index, settings);
        const float positionY = firstY + static_cast<float>(index) * spacing;
        if (screen_ == Screen::Options)
        {
            const float textY = y(positionY + 12.0f);
            /**
             * @brief Draws duke big text using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param textY The text y value used by this operation.
             * @param label The label value used by this operation.
             * @param scale The scale value used by this operation.
             * @param false The false value used by this operation.
             * @return The draw duke big text value.
             */
            DrawDukeBigText(view, assets, x(40.0f), textY, label, scale, false);
            if (index == 0)
                /**
                 * @brief Draws duke mini text using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param f The f value used by this operation.
                 * @param true The true value used by this operation.
                 * @return The draw duke mini text value.
                 */
                DrawDukeMiniText(view, assets, x(282.0f), y(positionY),
                    settings.detailHigh ? "HIGH" : "LOW", scale * 1.5f, true);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 1)
                /**
                 * @brief Draws duke mini text using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param f The f value used by this operation.
                 * @param true The true value used by this operation.
                 * @return The draw duke mini text value.
                 */
                DrawDukeMiniText(view, assets, x(282.0f), y(positionY),
                    settings.shadowsEnabled ? "ON" : "OFF", scale * 1.5f, true);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 2)
                /**
                 * @brief Draws duke mini text using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param screenTilting The screen tilting value used by this operation.
                 * @param f The f value used by this operation.
                 * @param true The true value used by this operation.
                 * @return The draw duke mini text value.
                 */
                DrawDukeMiniText(view, assets, x(282.0f), y(positionY),
                    settings.screenTilting == 0 ? "OFF" :
                    (settings.screenTilting == 1 ? "ON" : "FULL"),
                    scale * 1.5f, true);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 3)
                /**
                 * @brief Draws menu slider using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param scale The scale value used by this operation.
                 * @param screenSize The screen size value used by this operation.
                 * @return The draw menu slider value.
                 */
                DrawMenuSlider(view, assets, x(247.0f), y(positionY + 4.0f),
                               scale, settings.screenSize, 0.0, 64.0);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 4)
                /**
                 * @brief Draws menu slider using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param scale The scale value used by this operation.
                 * @param brightness The brightness value used by this operation.
                 * @return The draw menu slider value.
                 */
                DrawMenuSlider(view, assets, x(247.0f), y(positionY + 4.0f),
                               scale, settings.brightness, 0.0, 63.0);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 5)
                /**
                 * @brief Draws menu slider using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param scale The scale value used by this operation.
                 * @param mouseSensitivity The mouse sensitivity value used by this operation.
                 * @return The draw menu slider value.
                 */
                DrawMenuSlider(view, assets, x(247.0f), y(positionY + 4.0f),
                               scale, settings.mouseSensitivity, 0.1, 10.0);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 6)
                /**
                 * @brief Draws duke mini text using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param f The f value used by this operation.
                 * @param true The true value used by this operation.
                 * @return The draw duke mini text value.
                 */
                DrawDukeMiniText(view, assets, x(282.0f), y(positionY),
                    settings.invertMouse ? "ON" : "OFF", scale * 1.5f, true);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 8)
                /**
                 * @brief Draws duke mini text using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param f The f value used by this operation.
                 * @param true The true value used by this operation.
                 * @return The draw duke mini text value.
                 */
                DrawDukeMiniText(view, assets, x(282.0f), y(positionY),
                    settings.parentalLock ? "ON" : "OFF", scale * 1.5f, true);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 9)
                /**
                 * @brief Draws duke mini text using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param f The f value used by this operation.
                 * @param true The true value used by this operation.
                 * @return The draw duke mini text value.
                 */
                DrawDukeMiniText(view, assets, x(282.0f), y(positionY),
                    settings.recordingDemo ? "ON" : "OFF", scale * 1.5f, true);
        /**
         * @brief Handles if for this part of Duke3D.
         * @param screen_ The screen_ value used by this operation.
         * @return The if value.
         */
        } else if (screen_ == Screen::Sounds)
        {
            const float textY = y(positionY + 12.0f);
            /**
             * @brief Draws duke big text using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param textY The text y value used by this operation.
             * @param label The label value used by this operation.
             * @param scale The scale value used by this operation.
             * @param false The false value used by this operation.
             * @return The draw duke big text value.
             */
            DrawDukeBigText(view, assets, x(40.0f), textY, label, scale, false);
            if (index == 0)
                /**
                 * @brief Draws duke mini text using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param f The f value used by this operation.
                 * @param true The true value used by this operation.
                 * @return The draw duke mini text value.
                 */
                DrawDukeMiniText(view, assets, x(282.0f), y(positionY),
                    settings.soundEnabled ? "ON" : "OFF", scale * 1.5f, true);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 1)
                /**
                 * @brief Draws duke mini text using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param f The f value used by this operation.
                 * @param true The true value used by this operation.
                 * @return The draw duke mini text value.
                 */
                DrawDukeMiniText(view, assets, x(282.0f), y(positionY),
                    settings.musicEnabled ? "ON" : "OFF", scale * 1.5f, true);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 2)
                /**
                 * @brief Draws menu slider using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param scale The scale value used by this operation.
                 * @param soundVolume The sound volume value used by this operation.
                 * @return The draw menu slider value.
                 */
                DrawMenuSlider(view, assets, x(247.0f), y(positionY + 4.0f),
                               scale, settings.soundVolume, 0.0, 255.0);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 3)
                /**
                 * @brief Draws menu slider using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param scale The scale value used by this operation.
                 * @param musicVolume The music volume value used by this operation.
                 * @return The draw menu slider value.
                 */
                DrawMenuSlider(view, assets, x(247.0f), y(positionY + 4.0f),
                               scale, settings.musicVolume, 0.0, 255.0);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 4)
                /**
                 * @brief Draws duke mini text using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param f The f value used by this operation.
                 * @param true The true value used by this operation.
                 * @return The draw duke mini text value.
                 */
                DrawDukeMiniText(view, assets, x(282.0f), y(positionY),
                    settings.dukeTalkEnabled ? "ON" : "OFF", scale * 1.5f, true);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 5)
                /**
                 * @brief Draws duke mini text using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param f The f value used by this operation.
                 * @param true The true value used by this operation.
                 * @return The draw duke mini text value.
                 */
                DrawDukeMiniText(view, assets, x(282.0f), y(positionY),
                    settings.ambienceEnabled ? "ON" : "OFF", scale * 1.5f, true);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param index Index of the requested item.
             * @return The if value.
             */
            else if (index == 6)
                /**
                 * @brief Draws duke mini text using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param f The f value used by this operation.
                 * @param true The true value used by this operation.
                 * @return The draw duke mini text value.
                 */
                DrawDukeMiniText(view, assets, x(282.0f), y(positionY),
                    settings.reverseStereo ? "ON" : "OFF", scale * 1.5f, true);
        /**
         * @brief Handles if for this part of Duke3D.
         * @param screen_ The screen_ value used by this operation.
         * @return The if value.
         */
        } else if (screen_ == Screen::ParentalLock)
        {
            /**
             * @brief Draws duke big text using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param centerX The center x value used by this operation.
             * @param label The label value used by this operation.
             * @param scale The scale value used by this operation.
             * @return The draw duke big text value.
             */
            DrawDukeBigText(view, assets, centerX, y(positionY), label, scale);
            if (index == 0)
                /**
                 * @brief Draws duke mini text using the supplied position and size.
                 * @param view The view value used by this operation.
                 * @param assets The assets value used by this operation.
                 * @param f The f value used by this operation.
                 * @param true The true value used by this operation.
                 * @return The draw duke mini text value.
                 */
                DrawDukeMiniText(view, assets, x(270.0f), y(positionY),
                    settings.parentalLock ? "ON" : "OFF", scale * 1.55f, true);
        } else
            /**
             * @brief Draws duke big text using the supplied position and size.
             * @param view The view value used by this operation.
             * @param assets The assets value used by this operation.
             * @param centerX The center x value used by this operation.
             * @param label The label value used by this operation.
             * @param scale The scale value used by this operation.
             * @return The draw duke big text value.
             */
            DrawDukeBigText(view, assets, centerX, y(positionY), label, scale);
    }

    if (count > 0)
    {
        const float positionY = firstY + static_cast<float>(selection_) * spacing;
        /**
         * @brief Draws menu cursor using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param positionY The position y value used by this operation.
         * @param scale The scale value used by this operation.
         * @param offsetX The offset x value used by this operation.
         * @param offsetY The offset y value used by this operation.
         * @param animationTimeSeconds_ The animation time seconds_ value used by this operation.
         * @return The draw menu cursor value.
         */
        DrawMenuCursor(view, assets, positionY, scale, offsetX, offsetY,
                       animationTimeSeconds_);
    }

    if (screen_ == Screen::ConfirmQuit)
        /**
         * @brief Draws duke mini text using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param f The f value used by this operation.
         * @return The draw duke mini text value.
         */
        DrawDukeMiniText(view, assets, x(82.0f), y(150.0f),
                         "ENTER TO CONFIRM", scale * 1.55f);

    if (!message.empty())
        /**
         * @brief Draws duke mini text using the supplied position and size.
         * @param view The view value used by this operation.
         * @param assets The assets value used by this operation.
         * @param message Text to show to the player.
         * @param f The f value used by this operation.
         * @return The draw duke mini text value.
         */
        DrawDukeMiniText(view, assets, x(12.0f), y(184.0f),
                         message, scale * 1.25f);
}

