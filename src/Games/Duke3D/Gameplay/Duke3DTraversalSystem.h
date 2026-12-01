#pragma once

#include <SDK/BuildGame.h>

#include <cstdint>
#include <string>
#include <vector>

struct BuildSector;

class Duke3DPlayerController;

struct Duke3DTraversalProfile
{
    bool underwater = false;
    bool onLadder = false;
    double horizontalScale = 1.0;
    double gravityScale = 1.0;
    double climbSpeed = 0.0;
};

class Duke3DTraversalSystem final
{
public:
    bool Initialize(const BuildGameImports &imports, Duke3DPlayerController &player,
                    std::string *error = nullptr);
    bool LoadFromText(const std::string &source, std::string *error = nullptr);
    void Shutdown() noexcept;
    void FixedUpdate() noexcept;

    bool RegisterWaterSector(std::int16_t lotag, std::int16_t hitag,
                             double horizontalScale, double gravityScale);
    bool RegisterLadderSector(std::int16_t lotag, std::int16_t hitag,
                              double climbSpeed);
    Duke3DTraversalProfile Resolve(const BuildSector &sector) const noexcept;
    const Duke3DTraversalProfile &GetCurrentProfile() const noexcept;

private:
    struct Rule
    {
        std::int16_t lotag = 0;
        std::int16_t hitag = -1;
        Duke3DTraversalProfile profile;
    };

    const BuildGameImports *imports_ = nullptr;
    Duke3DPlayerController *player_ = nullptr;
    std::vector<Rule> waterRules_;
    std::vector<Rule> ladderRules_;
    Duke3DTraversalProfile current_;
};
