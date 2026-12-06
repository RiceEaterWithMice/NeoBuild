#pragma once

#include <SDK/BuildGame.h>

#include <cstdint>
#include <string>
#include <vector>

class Duke3DEpisodeSystem final
{
public:
    enum class Stage : std::uint8_t
    {
        Playing,
        Intermission,
        Complete
    };

    struct Level
    {
        std::string mapName;
        std::string title;
        std::uint32_t parSeconds = 0;
        std::string nextMap;
        std::string secretMap;
    };

    struct Stats
    {
        double elapsedSeconds = 0.0;
        std::uint32_t kills = 0;
        std::uint32_t pickups = 0;
        std::uint32_t secrets = 0;
    };

    struct SaveState
    {
        std::string mapName;
        Stats stats;
    };

    bool Initialize(const BuildGameImports &imports, std::string *error = nullptr);
    bool LoadFromText(const std::string &source, std::string *error = nullptr);
    void Shutdown() noexcept;
    void BeginLevel(const std::string &mapName) noexcept;
    void FixedUpdate(double deltaSeconds) noexcept;
    void AddKill() noexcept;
    void AddPickup() noexcept;
    void AddSecret() noexcept;

    bool TryExit(std::int16_t lotag, std::int16_t hitag) noexcept;
    bool Continue() noexcept;
    void EndGame() noexcept;
    bool ConsumeTransition(std::string &mapName);

    Stage GetStage() const noexcept;
    const Stats &GetStats() const noexcept;
    const Level *GetCurrentLevel() const noexcept;
    const std::string &GetCurrentMap() const noexcept;
    const std::string &GetStartMap() const noexcept;
    SaveState CaptureSaveState() const;
    bool ValidateSaveState(const SaveState &state) const noexcept;
    bool RestoreSaveState(const SaveState &state) noexcept;
    std::size_t GetLevelCount() const noexcept;
    const Level *GetLevelAt(std::size_t index) const noexcept;

private:
    struct ExitRule
    {
        std::int16_t lotag = 0;
        std::int16_t hitag = -1;
        bool secret = false;
        std::string targetMap;
    };

    const Level *FindLevel(const std::string &mapName) const noexcept;
    bool Parse(const std::string &source, std::string *error);

    const BuildGameImports *imports_ = nullptr;
    std::vector<Level> levels_;
    std::vector<ExitRule> exits_;
    std::string startMap_;
    std::string currentMap_;
    std::string pendingMap_;
    Stats stats_;
    Stage stage_ = Stage::Playing;
    bool transitionPending_ = false;
};
