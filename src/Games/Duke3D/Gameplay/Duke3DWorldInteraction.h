#pragma once

#include <SDK/BuildGame.h>

struct BuildNearTagResult;

#include <cstdint>
#include <vector>

class Duke3DWorldInteraction final
{
public:
    struct MotionSaveState
    {
        std::int32_t sector = -1;
        bool ceiling = true;
        double closedPosition = 0.0;
        double openPosition = 0.0;
        double targetPosition = 0.0;
        double speed = 0.0;
    };

    bool Initialize(const BuildGameImports &imports);
    void Shutdown() noexcept;
    bool RegisterRule(std::int16_t lotag, std::int16_t hitag,
                      bool moveCeiling, double openPosition, double speed);
    bool Interact();
    bool ActivateByTag(std::int16_t lotag, std::int16_t hitag);
    void FixedUpdate(double deltaSeconds);
    bool HasActiveMotion() const noexcept;
    std::vector<MotionSaveState> CaptureSaveState() const;
    bool RestoreSaveState(const std::vector<MotionSaveState> &state) noexcept;

private:
    enum class Surface : std::uint8_t { Ceiling, Floor };

    struct Rule
    {
        std::int16_t lotag = 0;
        std::int16_t hitag = 0;
        Surface surface = Surface::Ceiling;
        double openPosition = 0.0;
        double speed = 0.0;
    };

    struct Motion
    {
        std::int32_t sector = -1;
        Surface surface = Surface::Ceiling;
        double closedPosition = 0.0;
        double openPosition = 0.0;
        double targetPosition = 0.0;
        double speed = 0.0;
    };

    const Rule *FindRule(std::int16_t lotag, std::int16_t hitag) const noexcept;
    bool ActivateTag(const BuildNearTagResult &tag);
    std::int32_t FindTargetSector(const BuildNearTagResult &tag) const noexcept;
    double GetSurfacePosition(std::int32_t sector, Surface surface) const noexcept;
    void SetSurfacePosition(std::int32_t sector, Surface surface, double position) noexcept;

    const BuildGameImports *imports_ = nullptr;
    std::vector<Rule> rules_;
    std::vector<Motion> motions_;
};
