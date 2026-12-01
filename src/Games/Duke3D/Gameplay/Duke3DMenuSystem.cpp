#include "Duke3DMenuSystem.h"

#include "Duke3DSettings.h"

#include <array>
#include <string>

namespace
{
const std::array<const char *, 9> MenuLabels = {
    "Resume", "Restart level", "Quick save", "Quick load",
    "Always run", "Invert mouse", "Mouse sensitivity -", "Mouse sensitivity +", "Quit"
};
}

void Duke3DMenuSystem::Open() noexcept
{
    open_ = true;
}

void Duke3DMenuSystem::Close() noexcept
{
    open_ = false;
}

bool Duke3DMenuSystem::IsOpen() const noexcept
{
    return open_;
}

Duke3DMenuSystem::Action Duke3DMenuSystem::HandleInput(const BuildInputEvent &event) noexcept
{
    if (!open_ || event.type != BuildInputEventType::KeyDown || event.repeat)
        return Action::None;

    if (event.key == BuildKey::Escape || event.key == BuildKey::P)
    {
        Close();
        return Action::Resume;
    }

    if (event.key == BuildKey::Up)
    {
        selection_ = selection_ == 0 ? ItemCount - 1 : selection_ - 1;
        return Action::None;
    }
    if (event.key == BuildKey::Down)
    {
        selection_ = (selection_ + 1) % ItemCount;
        return Action::None;
    }
    if (event.key != BuildKey::Enter && event.key != BuildKey::KeypadEnter)
        return Action::None;

    switch (selection_)
    {
    case 0: Close(); return Action::Resume;
    case 1: return Action::RestartLevel;
    case 2: return Action::SaveGame;
    case 3: return Action::LoadGame;
    case 4: return Action::ToggleAlwaysRun;
    case 5: return Action::ToggleInvertMouse;
    case 6: return Action::SensitivityDown;
    case 7: return Action::SensitivityUp;
    case 8: return Action::Quit;
    default: return Action::None;
    }
}

void Duke3DMenuSystem::Render(BuildGameView &view, std::uint32_t width,
                              std::uint32_t height, const Duke3DSettings &settings,
                              std::int32_t lives, std::int32_t score) const
{
    if (!open_) return;

    const float centerX = static_cast<float>(width) * 0.5f;
    const float centerY = static_cast<float>(height) * 0.5f;
    const float left = centerX - 105.0f;
    const float top = centerY - 118.0f;
    view.DrawLine(left - 14.0f, top - 18.0f, left + 218.0f, top - 18.0f, 31, 2.0f);
    view.DrawLine(left - 14.0f, top + 190.0f, left + 218.0f, top + 190.0f, 31, 2.0f);
    view.DrawText(left, top - 4.0f, "PAUSED", 31, false);

    for (std::size_t index = 0; index < MenuLabels.size(); ++index)
    {
        std::string label = index == selection_ ? "> " : "  ";
        label += MenuLabels[index];
        if (index == 4) label += settings.alwaysRun ? " [ON]" : " [OFF]";
        if (index == 5) label += settings.invertMouse ? " [ON]" : " [OFF]";
        if (index == 6 || index == 7)
            label += " [" + std::to_string(settings.mouseSensitivity).substr(0, 4) + "]";
        view.DrawText(left, top + 24.0f + static_cast<float>(index) * 19.0f,
                      label, index == selection_ ? 31 : 23, false);
    }

    view.DrawText(left, top + 218.0f,
        "LIVES " + std::to_string(lives) + "  SCORE " + std::to_string(score), 31, true);
    view.DrawText(left, top + 238.0f, "UP/DOWN SELECT  ENTER CHOOSE", 23, true);
}

std::size_t Duke3DMenuSystem::GetSelection() const noexcept
{
    return selection_;
}
