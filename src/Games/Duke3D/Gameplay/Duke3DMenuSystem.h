#pragma once

#include <SDK/BuildGame.h>

#include <cstddef>
#include <cstdint>

struct Duke3DSettings;

class Duke3DMenuSystem final
{
public:
    enum class Action : std::uint8_t
    {
        None,
        Resume,
        RestartLevel,
        SaveGame,
        LoadGame,
        ToggleAlwaysRun,
        ToggleInvertMouse,
        SensitivityDown,
        SensitivityUp,
        Quit
    };

    void Open() noexcept;
    void Close() noexcept;
    bool IsOpen() const noexcept;
    Action HandleInput(const BuildInputEvent &event) noexcept;
    void Render(BuildGameView &view, std::uint32_t width, std::uint32_t height,
                const Duke3DSettings &settings, std::int32_t lives,
                std::int32_t score) const;
    std::size_t GetSelection() const noexcept;

private:
    static constexpr std::size_t ItemCount = 9;
    std::size_t selection_ = 0;
    bool open_ = false;
};
