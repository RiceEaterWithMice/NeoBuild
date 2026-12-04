#pragma once

#include <SDK/BuildGame.h>
#include "Duke3DSoundBank.h"

#include <cstddef>
#include <cstdint>
#include <vector>

class Duke3DPlayerController;
class Duke3DWorldInteraction;
class Duke3DMapEventSystem;

class Duke3DWorldSimulation final
{
public:
    struct WallMotionSaveState
    {
        std::uint32_t ruleIndex = 0;
        double progress = 0.0;
        double targetProgress = 0.0;
    };

    struct SaveState
    {
        std::vector<WallMotionSaveState> wallMotions;
        std::vector<double> hazardCooldowns;
    };

    bool Initialize(const BuildGameImports &imports,
                    Duke3DPlayerController &player,
                    Duke3DWorldInteraction &interactions,
                    Duke3DSoundBank *sounds = nullptr);
    void Shutdown() noexcept;
    void SetMapEventSystem(Duke3DMapEventSystem *mapEvents) noexcept;
    bool RegisterWallMover(std::int16_t lotag, std::int16_t hitag,
                           std::int32_t wallIndex, double moveX,
                           double moveY, double speed);
    bool RegisterTransporter(std::int16_t lotag, std::int16_t hitag,
                             const BuildVector3 &destination,
                             std::int32_t destinationSector,
                             std::int32_t angle);
    bool RegisterHazard(std::int16_t lotag, std::int16_t hitag,
                        std::int32_t damage, double interval);
    bool Interact();
    bool ActivateByTag(std::int16_t lotag, std::int16_t hitag);
    void FixedUpdate(double deltaSeconds);
    std::size_t GetActiveWallMoverCount() const noexcept;
    std::vector<WallMotionSaveState> CaptureWallMotionState() const;
    bool ValidateSaveState(const SaveState &state) const noexcept;
    bool RestoreSaveState(const SaveState &state) noexcept;
    SaveState CaptureSaveState() const;

private:
    enum class RuleType : std::uint8_t { WallMover, Transporter, Hazard };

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

    struct WallMotion
    {
        std::uint32_t ruleIndex = 0;
        double progress = 0.0;
        double targetProgress = 1.0;
    };

    bool ActivateRule(std::size_t ruleIndex);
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
