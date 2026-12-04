/**
 * @file Duke3DWorldSimulation.h
 * @brief Updates the parts of the map that change while the game is running.
 */
#pragma once

#include <SDK/BuildGame.h>
#include "Duke3DSoundBank.h"

#include <cstddef>
#include <cstdint>
#include <vector>

class Duke3DPlayerController;
class Duke3DWorldInteraction;
class Duke3DMapEventSystem;

/**
 * @brief Updates the parts of the map that change while the game is running.
 */
class Duke3DWorldSimulation final
{
public:
    /**
     * @brief Stores the wall motion save state data used by this part of NeoBuild.
     */
    struct WallMotionSaveState
    {
        std::uint32_t ruleIndex = 0;
        double progress = 0.0;
        double targetProgress = 0.0;
    };

    /**
     * @brief Stores the save state data used by this part of NeoBuild.
     */
    struct SaveState
    {
        std::vector<WallMotionSaveState> wallMotions;
        std::vector<double> hazardCooldowns;
    };

    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @param player Player state used by this system.
     * @param interactions The interactions value used by this operation.
     * @param sounds The sounds value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports,
                    Duke3DPlayerController &player,
                    Duke3DWorldInteraction &interactions,
                    Duke3DSoundBank *sounds = nullptr);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;
    /**
     * @brief Sets the map event system to the value supplied by the caller.
     * @param mapEvents The map events value used by this operation.
     */
    void SetMapEventSystem(Duke3DMapEventSystem *mapEvents) noexcept;
    /**
     * @brief Handles register wall mover for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @param wallIndex The wall index value used by this operation.
     * @param moveX The move x value used by this operation.
     * @param moveY The move y value used by this operation.
     * @param speed The speed value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RegisterWallMover(std::int16_t lotag, std::int16_t hitag,
                           std::int32_t wallIndex, double moveX,
                           double moveY, double speed);
    /**
     * @brief Handles register transporter for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @param destination The destination value used by this operation.
     * @param destinationSector The destination sector value used by this operation.
     * @param angle Direction in Build's angle units.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RegisterTransporter(std::int16_t lotag, std::int16_t hitag,
                             const BuildVector3 &destination,
                             std::int32_t destinationSector,
                             std::int32_t angle);
    /**
     * @brief Handles register hazard for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @param damage The damage value used by this operation.
     * @param interval The interval value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RegisterHazard(std::int16_t lotag, std::int16_t hitag,
                        std::int32_t damage, double interval);
    /**
     * @brief Handles interact for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Interact();
    /**
     * @brief Handles activate by tag for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ActivateByTag(std::int16_t lotag, std::int16_t hitag);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void FixedUpdate(double deltaSeconds);
    /**
     * @brief Returns the current active wall mover count.
     * @return The active wall mover count value.
     */
    std::size_t GetActiveWallMoverCount() const noexcept;
    /**
     * @brief Handles capture wall motion state for this object.
     * @return The capture wall motion state value.
     */
    std::vector<WallMotionSaveState> CaptureWallMotionState() const;
    /**
     * @brief Handles validate save state for this object.
     * @param state Game state used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ValidateSaveState(const SaveState &state) const noexcept;
    /**
     * @brief Handles restore save state for this object.
     * @param state Game state used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RestoreSaveState(const SaveState &state) noexcept;
    /**
     * @brief Handles capture save state for this object.
     * @return The capture save state value.
     */
    SaveState CaptureSaveState() const;

private:
    /**
     * @brief Lists the values used for rule type.
     */
    enum class RuleType : std::uint8_t { WallMover, Transporter, Hazard };

    /**
     * @brief Stores the rule data used by this part of NeoBuild.
     */
    struct Rule
    {
        RuleType type = RuleType::WallMover;
        std::int16_t lotag = 0;
        std::int16_t hitag = 0;
        std::int32_t wallIndex = -1;
        std::int32_t endWallIndex = -1;
        std::int32_t startX = 0;
        std::int32_t startY = 0;
        std::int32_t endX = 0;
        std::int32_t endY = 0;
        double moveX = 0.0;
        double moveY = 0.0;
        double speed = 0.0;
        BuildVector3 destination{};
        std::int32_t destinationSector = -1;
        std::int32_t angle = 0;
        std::int32_t damage = 0;
        double interval = 0.0;
    };

    /**
     * @brief Stores the wall motion data used by this part of NeoBuild.
     */
    struct WallMotion
    {
        std::uint32_t ruleIndex = 0;
        double progress = 0.0;
        double targetProgress = 1.0;
    };

    /**
     * @brief Handles activate rule for this object.
     * @param ruleIndex The rule index value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ActivateRule(std::size_t ruleIndex);
    /**
     * @brief Sets the wall progress to the value supplied by the caller.
     * @param rule The rule value used by this operation.
     * @param progress The progress value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool SetWallProgress(const Rule &rule, double progress) noexcept;

    const BuildGameImports *imports_ = nullptr;
    Duke3DPlayerController *player_ = nullptr;
    Duke3DWorldInteraction *interactions_ = nullptr;
    Duke3DSoundBank *sounds_ = nullptr;
    Duke3DMapEventSystem *mapEvents_ = nullptr;
    std::vector<Rule> rules_;
    std::vector<WallMotion> wallMotions_;
    std::vector<double> hazardCooldowns_;
};
