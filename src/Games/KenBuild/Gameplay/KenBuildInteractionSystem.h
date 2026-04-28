#pragma once

#include "../../../SDK/BuildGame.h"

#include <cstdint>
#include <vector>

class KenBuildPlayerController;

class KenBuildInteractionSystem final
{
public:
    bool Initialize(const BuildGameImports &imports, KenBuildPlayerController &player);
    void Shutdown() noexcept;
    void HandleInput(const BuildInputEvent &event) noexcept;
    void FixedUpdate(double deltaSeconds);

private:
    void RunKenBuildTick();
    void UseTarget();
    void UpdateWaterFountain();
    void ActivateSectorHitag(std::int16_t hitag);
    void OperateSector(std::size_t sectorIndex);
    void ToggleSwitchTexture(std::int16_t &texture, bool &oneShot);
    void UpdateDoorAnimations();
    void UpdatePickups();
    void UpdateRespawningPickups();

    struct DoorAnimation
    {
        std::size_t sector = 0;
        double closedCeiling = 0.0;
        double closedFloor = 0.0;
        double openCeiling = 0.0;
        double openFloor = 0.0;
        double targetCeiling = 0.0;
        double targetFloor = 0.0;
        double speed = 6.0;
        bool isOpen = false;
        bool targetOpen = false;
        bool animating = false;
    };

    const BuildGameImports *imports_ = nullptr;
    KenBuildPlayerController *player_ = nullptr;
    bool usePressed_ = false;
    std::int32_t fountainWall_ = -1;
    std::int32_t fountainClock_ = 0;
    std::int32_t previousSector_ = -1;
    double tickAccumulator_ = 0.0;
    std::vector<DoorAnimation> doors_;
};
