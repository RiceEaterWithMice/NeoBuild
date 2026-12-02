#include "Duke3DMenuSystem.h"

#include "Duke3DSettings.h"

#include <Assets/BuildAssetManager.h>

#include <algorithm>
#include <array>
#include <iterator>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

namespace
{
constexpr std::uint32_t MenuScreenTile = 2456;
constexpr std::uint32_t MenuBarTile = 2457;
constexpr std::uint32_t DukeLogoTile = 2499;
constexpr std::uint32_t PlutoTile = 2503;
constexpr float MenuWidth = 320.0f;
constexpr float MenuHeight = 200.0f;

bool HasMenuTile(BuildAssetManager *assets, std::uint32_t tileIndex)
{
    if (!assets) return false;
    const BuildTile *tile = assets->GetTile(tileIndex);
    return tile && tile->width > 0 && tile->height > 0 &&
        static_cast<std::uint64_t>(tile->width) * tile->height == tile->pixels.size();
}

void DrawMenuTile(BuildGameView &view, BuildAssetManager *assets,
                  std::uint32_t tileIndex, float centerX, float centerY,
                  float scale, float maximumWidth = 0.0f,
                  float maximumHeight = 0.0f)
{
    if (!assets)
        throw std::runtime_error("Duke3D menu requires the asset manager");
    const BuildTile *tile = assets->GetTile(tileIndex);
    if (!tile || tile->width == 0 || tile->height == 0)
        throw std::runtime_error("Duke3D menu is missing required ART tile " +
                                 std::to_string(tileIndex));

    float width = static_cast<float>(tile->width) * scale;
    float height = static_cast<float>(tile->height) * scale;
    if (maximumWidth > 0.0f && width > maximumWidth)
    {
        const float ratio = maximumWidth / width;
        width *= ratio;
        height *= ratio;
    }
    if (maximumHeight > 0.0f && height > maximumHeight)
    {
        const float ratio = maximumHeight / height;
        width *= ratio;
        height *= ratio;
    }
    view.DrawRotatedTile(tileIndex, 0, 0, centerX, centerY,
                         width, height, 0.0f);
}
}

void Duke3DMenuSystem::SetEpisodes(
    std::vector<std::pair<std::string, std::string>> episodes)
{
    episodes_ = std::move(episodes);
    if (episodes_.empty())
        episodes_.push_back({ "Episode 1", "E1L1.MAP" });
    selectedEpisode_ = std::min(selectedEpisode_, episodes_.size() - 1);
}

void Duke3DMenuSystem::OpenMain(bool hasGame) noexcept
{
    hasGame_ = hasGame;
    screen_ = Screen::Main;
    parentScreen_ = Screen::Main;
    selection_ = 0;
}

void Duke3DMenuSystem::OpenPause() noexcept
{
    hasGame_ = true;
    screen_ = Screen::Pause;
    parentScreen_ = Screen::Pause;
    selection_ = 0;
}

void Duke3DMenuSystem::Close() noexcept
{
    screen_ = Screen::Closed;
    selection_ = 0;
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
    case Screen::Main: return 7;
    case Screen::Pause: return 7;
    case Screen::Episode: return std::max<std::size_t>(1, episodes_.size());
    case Screen::Difficulty: return 4;
    case Screen::LoadGame:
    case Screen::SaveGame: return 8;
    case Screen::Options: return 5;
    case Screen::Help:
    case Screen::Credits: return 1;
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
    if (screen_ == Screen::Pause)
        return;

    if (screen_ == Screen::Main)
        return;

    if (screen_ == Screen::Difficulty)
    {
        screen_ = Screen::Episode;
        selection_ = selectedEpisode_;
    } else if (screen_ == Screen::Episode)
    {
        screen_ = hasGame_ ? Screen::Pause : Screen::Main;
        selection_ = 0;
    } else if (screen_ == Screen::Options || screen_ == Screen::Help ||
               screen_ == Screen::Credits || screen_ == Screen::LoadGame ||
               screen_ == Screen::SaveGame)
    {
        screen_ = parentScreen_;
        selection_ = 0;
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
        case 1: return Action::ContinueGame;
        case 2:
            parentScreen_ = Screen::Main;
            screen_ = Screen::LoadGame;
            selection_ = 0;
            selectedSlot_ = 1;
            return Action::None;
        case 3:
            parentScreen_ = Screen::Main;
            screen_ = Screen::Options;
            selection_ = 0;
            return Action::None;
        case 4:
            parentScreen_ = Screen::Main;
            screen_ = Screen::Help;
            selection_ = 0;
            return Action::None;
        case 5:
            parentScreen_ = Screen::Main;
            screen_ = Screen::Credits;
            selection_ = 0;
            return Action::None;
        case 6:
            parentScreen_ = Screen::Main;
            screen_ = Screen::ConfirmQuit;
            selection_ = 1;
            return Action::None;
        default: return Action::None;
        }
    case Screen::Pause:
        switch (selection_)
        {
        case 0: return Action::Resume;
        case 1: return Action::RestartLevel;
        case 2:
            parentScreen_ = Screen::Pause;
            screen_ = Screen::SaveGame;
            selection_ = 0;
            selectedSlot_ = 1;
            return Action::None;
        case 3:
            parentScreen_ = Screen::Pause;
            screen_ = Screen::LoadGame;
            selection_ = 0;
            selectedSlot_ = 1;
            return Action::None;
        case 4:
            parentScreen_ = Screen::Pause;
            screen_ = Screen::Options;
            selection_ = 0;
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
        case 0: return Action::ToggleAlwaysRun;
        case 1: return Action::ToggleInvertMouse;
        case 2: return Action::SensitivityDown;
        case 3: return Action::SensitivityUp;
        case 4:
            screen_ = parentScreen_;
            selection_ = 0;
            return Action::None;
        default: return Action::None;
        }
    case Screen::Help:
    case Screen::Credits:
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

    if (event.type != BuildInputEventType::KeyDown &&
        event.type != BuildInputEventType::MouseButtonDown)
        return Action::None;
    if (event.type == BuildInputEventType::KeyDown && event.repeat)
        return Action::None;

    if (event.type == BuildInputEventType::KeyDown)
    {
        if (event.key == BuildKey::Escape ||
            (screen_ == Screen::Pause && event.key == BuildKey::P))
        {
            if (screen_ == Screen::Pause) return Action::Resume;
            GoBack();
            return Action::None;
        }
        if (event.key == BuildKey::Up)
        {
            MoveSelection(-1);
            return Action::None;
        }
        if (event.key == BuildKey::Down)
        {
            MoveSelection(1);
            return Action::None;
        }
        if (event.key == BuildKey::Home)
        {
            selection_ = 0;
            if (screen_ == Screen::Episode) selectedEpisode_ = 0;
            if (screen_ == Screen::Difficulty) selectedDifficulty_ = 0;
            if (screen_ == Screen::LoadGame || screen_ == Screen::SaveGame)
                selectedSlot_ = 1;
            return Action::None;
        }
        if (event.key == BuildKey::End)
        {
            selection_ = GetItemCount() == 0 ? 0 : GetItemCount() - 1;
            if (screen_ == Screen::Episode) selectedEpisode_ = selection_;
            if (screen_ == Screen::Difficulty) selectedDifficulty_ = static_cast<std::uint8_t>(selection_);
            if (screen_ == Screen::LoadGame || screen_ == Screen::SaveGame)
                selectedSlot_ = static_cast<std::uint32_t>(selection_ + 1);
            return Action::None;
        }
        if (event.key != BuildKey::Enter && event.key != BuildKey::KeypadEnter &&
            event.key != BuildKey::Space)
            return Action::None;
    } else if (event.mouseButton != 1)
        return Action::None;

    return Activate();
}

std::string Duke3DMenuSystem::GetItemLabel(
    std::size_t index, const Duke3DSettings &settings) const
{
    static const std::array<const char *, 7> mainItems = {
        "NEW GAME", "CONTINUE GAME", "LOAD GAME", "OPTIONS", "HELP", "CREDITS", "QUIT"
    };
    static const std::array<const char *, 7> pauseItems = {
        "RESUME", "RESTART LEVEL", "SAVE GAME", "LOAD GAME",
        "OPTIONS", "RETURN TO MAIN MENU", "QUIT GAME"
    };
    static const std::array<const char *, 4> skillItems = {
        "PIECE OF CAKE", "LET'S ROCK", "COME GET SOME", "DAMN I'M GOOD"
    };
    static const std::array<const char *, 2> quitItems = { "YES, QUIT", "NO, GO BACK" };

    switch (screen_)
    {
    case Screen::Main: return index < mainItems.size() ? mainItems[index] : std::string{};
    case Screen::Pause: return index < pauseItems.size() ? pauseItems[index] : std::string{};
    case Screen::Episode:
        return index < episodes_.size() ? episodes_[index].first : "EPISODE";
    case Screen::Difficulty:
        return index < skillItems.size() ? skillItems[index] : std::string{};
    case Screen::LoadGame:
    case Screen::SaveGame:
        return "SLOT " + std::to_string(index + 1);
    case Screen::Options:
        switch (index)
        {
        case 0: return std::string("ALWAYS RUN: ") + (settings.alwaysRun ? "ON" : "OFF");
        case 1: return std::string("INVERT MOUSE: ") + (settings.invertMouse ? "ON" : "OFF");
        case 2: return "MOUSE SENSITIVITY -";
        case 3: return "MOUSE SENSITIVITY +";
        case 4: return "BACK";
        default: return {};
        }
    case Screen::ConfirmQuit:
        return index < quitItems.size() ? quitItems[index] : std::string{};
    case Screen::Help:
    case Screen::Credits:
        return "BACK";
    case Screen::Closed:
    default:
        return {};
    }
}

void Duke3DMenuSystem::Render(BuildGameView &view, BuildAssetManager *assets,
                              std::uint32_t width, std::uint32_t height,
                              const Duke3DSettings &settings, std::int32_t lives,
                              std::int32_t score, const std::string &message) const
{
    if (!IsOpen() || width == 0 || height == 0) return;

    const float scale = std::min(static_cast<float>(width) / MenuWidth,
                                 static_cast<float>(height) / MenuHeight);
    const float offsetX = (static_cast<float>(width) - MenuWidth * scale) * 0.5f;
    const float offsetY = (static_cast<float>(height) - MenuHeight * scale) * 0.5f;
    const auto x = [offsetX, scale](float value) { return offsetX + value * scale; };
    const auto y = [offsetY, scale](float value) { return offsetY + value * scale; };
    const float centerX = x(160.0f);

    if (screen_ == Screen::Main)
    {
        DrawMenuTile(view, assets, DukeLogoTile, centerX, y(28.0f), scale,
                     250.0f * scale, 54.0f * scale);
        if (HasMenuTile(assets, PlutoTile))
            DrawMenuTile(view, assets, PlutoTile, x(260.0f), y(36.0f), scale,
                         40.0f * scale, 48.0f * scale);
    } else
    {
        DrawMenuTile(view, assets, MenuScreenTile, centerX, y(100.0f), scale,
                     MenuWidth * scale, MenuHeight * scale);
        DrawMenuTile(view, assets, MenuBarTile, centerX, y(19.0f), scale,
                     MenuWidth * scale, 22.0f * scale);
    }

    std::string heading;
    switch (screen_)
    {
    case Screen::Main: break;
    case Screen::Pause: heading = "GAME PAUSED"; break;
    case Screen::Episode: heading = "SELECT EPISODE"; break;
    case Screen::Difficulty: heading = "SELECT SKILL"; break;
    case Screen::LoadGame: heading = "LOAD GAME"; break;
    case Screen::SaveGame: heading = "SAVE GAME"; break;
    case Screen::Options: heading = "OPTIONS"; break;
    case Screen::Help: heading = "HELP"; break;
    case Screen::Credits: heading = "CREDITS"; break;
    case Screen::ConfirmQuit: heading = "QUIT GAME?"; break;
    case Screen::Closed: return;
    }
    if (screen_ != Screen::Main)
        view.DrawText(x(160.0f) - 54.0f, y(24.0f), heading, 31, false);

    if (screen_ == Screen::Help)
    {
        static const char *HelpLines[] = {
            "WASD OR ARROWS MOVE AND TURN",
            "MOUSE LOOKS AROUND",
            "SHIFT RUNS, CTRL CROUCHES",
            "SPACE JUMPS OR USES THE JETPACK",
            "LEFT MOUSE BUTTON FIRES",
            "1-0 SELECT WEAPONS, MOUSE WHEEL CYCLES",
            "B SELECTS ITEMS, V USES AN ITEM",
            "E USES A NEARBY OBJECT, TAB OPENS THE MAP",
            "ESC OR P OPENS THE PAUSE MENU"
        };
        for (std::size_t index = 0; index < std::size(HelpLines); ++index)
            view.DrawText(x(32.0f), y(54.0f + static_cast<float>(index) * 13.0f),
                          HelpLines[index], 31, true);
        view.DrawText(x(154.0f), y(181.0f), "BACK", 31, true);
    } else if (screen_ == Screen::Credits)
    {
        view.DrawText(x(160.0f) - 106.0f, y(88.0f),
                      "DUKE NUKEM 3D GAME MODULE", 31, true);
        view.DrawText(x(160.0f) - 106.0f, y(104.0f),
                      "BUILT FOR THE BUILT ENGINE PROJECT", 23, true);
        view.DrawText(x(160.0f) - 106.0f, y(120.0f),
                      "ORIGINAL GAME DATA IS NOT INCLUDED", 23, true);
        view.DrawText(x(160.0f) - 20.0f, y(154.0f), "BACK", 31, true);
    } else
    {
        const std::size_t count = GetItemCount();
        const float firstY = screen_ == Screen::Main ? 67.0f : 58.0f;
        const float spacing = screen_ == Screen::Main ? 16.0f : 15.0f;
        for (std::size_t index = 0; index < count; ++index)
        {
            const bool selected = index == selection_;
            std::string label = selected ? "> " : "  ";
            label += GetItemLabel(index, settings);
            const float positionY = firstY + static_cast<float>(index) * spacing;
            view.DrawText(x(82.0f), y(positionY), label,
                          selected ? 31 : 23, false);
        }
    }

    if (screen_ == Screen::Options)
    {
        view.DrawText(x(82.0f), y(142.0f),
            "SENSITIVITY: " + std::to_string(settings.mouseSensitivity).substr(0, 4),
            31, true);
    }
    if (screen_ == Screen::Pause && hasGame_)
        view.DrawText(x(82.0f), y(174.0f),
            "LIVES " + std::to_string(lives) + "  SCORE " + std::to_string(score),
            31, true);
    if (screen_ == Screen::ConfirmQuit)
        view.DrawText(x(82.0f), y(150.0f), "ENTER TO CONFIRM", 23, true);

    if (!message.empty())
        view.DrawText(x(12.0f), y(188.0f), message, 31, true);

    view.DrawText(x(82.0f), y(190.0f),
        "ARROWS SELECT   ENTER CHOOSE   ESC BACK", 23, true);
}
