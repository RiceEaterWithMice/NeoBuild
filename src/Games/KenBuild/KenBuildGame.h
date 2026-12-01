#pragma once

#include <SDK/BuildGame.h>

#include "Gameplay/KenBuildHud.h"
#include "Gameplay/KenBuildInteractionSystem.h"
#include "Gameplay/KenBuildPlayerController.h"
#include "Gameplay/KenBuildSound.h"

#include <cstdint>

class KenBuildGame final : public BuildGame
{
public:
    bool Initialize(const BuildGameImports &imports) override;
    void Shutdown() noexcept override;
    void HandleInput(const BuildInputEvent &event) override;
    void FixedUpdate(double deltaSeconds) override;
    void Update(double deltaSeconds) override;
    void Render(const BuildGameFrameContext &context) override;
    void OnResize(std::uint32_t width, std::uint32_t height) override;

private:
    bool LoadGameResources();
    bool CreatePlayer();
    void LoadOptionalVoxelAssets();

    const BuildGameImports *imports_ = nullptr;
    KenBuildPlayerController player_;
    KenBuildInteractionSystem interactions_;
    KenBuildHud hud_;
    KenBuildSound sound_;
    std::int32_t playerSprite_ = -1;
    bool showAutomap_ = false;
    bool initialized_ = false;
};
