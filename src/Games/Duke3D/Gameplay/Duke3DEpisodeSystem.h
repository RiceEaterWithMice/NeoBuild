/**
 * @file Duke3DEpisodeSystem.h
 * @brief Loads and tracks episodes, levels and game edition information.
 */
#pragma once

#include <SDK/BuildGame.h>

#include <cstdint>
#include <string>
#include <vector>

/**
 * @brief Loads and tracks episodes, levels and game edition information.
 */
class Duke3DEpisodeSystem final
{
public:
    /**
     * @brief Lists the values used for stage.
     */
    enum class Stage : std::uint8_t
    {
        Playing,
        Intermission,
        Complete
    };

    /**
     * @brief Stores the level data used by this part of NeoBuild.
     */
    struct Level
    {
        std::string mapName;
        std::string title;
        std::uint32_t parSeconds = 0;
        std::string nextMap;
        std::string secretMap;
    };

    /**
     * @brief Stores the stats data used by this part of NeoBuild.
     */
    struct Stats
    {
        double elapsedSeconds = 0.0;
        std::uint32_t kills = 0;
        std::uint32_t pickups = 0;
        std::uint32_t secrets = 0;
    };

    /**
     * @brief Stores the save state data used by this part of NeoBuild.
     */
    struct SaveState
    {
        std::string mapName;
        Stats stats;
    };

    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports, std::string *error = nullptr);
    /**
     * @brief Loads from text from the configured game data.
     * @param source The source value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadFromText(const std::string &source, std::string *error = nullptr);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;
    /**
     * @brief Starts level.
     * @param mapName Name of the map to load or start.
     */
    void BeginLevel(const std::string &mapName) noexcept;
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void FixedUpdate(double deltaSeconds) noexcept;
    /**
     * @brief Handles add kill for this object.
     */
    void AddKill() noexcept;
    /**
     * @brief Handles add pickup for this object.
     */
    void AddPickup() noexcept;
    /**
     * @brief Handles add secret for this object.
     */
    void AddSecret() noexcept;

    /**
     * @brief Handles try exit for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool TryExit(std::int16_t lotag, std::int16_t hitag) noexcept;
    /**
     * @brief Handles continue for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Continue() noexcept;
    /**
     * @brief Handles consume transition for this object.
     * @param mapName Name of the map to load or start.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ConsumeTransition(std::string &mapName);

    /**
     * @brief Returns the current stage.
     * @return The stage value.
     */
    Stage GetStage() const noexcept;
    /**
     * @brief Returns the current stats.
     * @return Reference to the current stats.
     */
    const Stats &GetStats() const noexcept;
    /**
     * @brief Returns the current current level.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const Level *GetCurrentLevel() const noexcept;
    /**
     * @brief Returns the current current map.
     * @return Reference to the current current map.
     */
    const std::string &GetCurrentMap() const noexcept;
    /**
     * @brief Returns the current start map.
     * @return Reference to the current start map.
     */
    const std::string &GetStartMap() const noexcept;
    /**
     * @brief Handles capture save state for this object.
     * @return The capture save state value.
     */
    SaveState CaptureSaveState() const;
    /**
     * @brief Handles validate save state for this object.
     * @param state The state value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ValidateSaveState(const SaveState &state) const noexcept;
    /**
     * @brief Handles restore save state for this object.
     * @param state The state value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RestoreSaveState(const SaveState &state) noexcept;
    /**
     * @brief Returns the current level count.
     * @return The level count value.
     */
    std::size_t GetLevelCount() const noexcept;
    /**
     * @brief Returns the current level at.
     * @param index Index of the requested item.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const Level *GetLevelAt(std::size_t index) const noexcept;

private:
    /**
     * @brief Stores the exit rule data used by this part of NeoBuild.
     */
    struct ExitRule
    {
        std::int16_t lotag = 0;
        std::int16_t hitag = -1;
        bool secret = false;
        std::string targetMap;
    };

    /**
     * @brief Finds level using the supplied value.
     * @param mapName Name of the map to load or start.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const Level *FindLevel(const std::string &mapName) const noexcept;
    /**
     * @brief Handles parse for this object.
     * @param source The source value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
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
