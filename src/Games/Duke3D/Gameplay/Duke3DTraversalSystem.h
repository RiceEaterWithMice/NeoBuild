/**
 * @file Duke3DTraversalSystem.h
 * @brief Handles player movement through water, ladders and other special surfaces.
 */
#pragma once

#include <SDK/BuildGame.h>

#include <cstdint>
#include <string>
#include <vector>

struct BuildSector;

class Duke3DPlayerController;

/**
 * @brief Stores the duke3 d traversal profile data used by this part of NeoBuild.
 */
struct Duke3DTraversalProfile
{
    bool underwater = false;
    bool onLadder = false;
    double horizontalScale = 1.0;
    double gravityScale = 1.0;
    double climbSpeed = 0.0;
};

/**
 * @brief Handles player movement through water, ladders and other special surfaces.
 */
class Duke3DTraversalSystem final
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @param player Player state used by this system.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports, Duke3DPlayerController &player,
                    std::string *error = nullptr);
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
     * @brief Advances game logic by one fixed simulation step.
     */
    void FixedUpdate() noexcept;

    /**
     * @brief Handles register water sector for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @param horizontalScale The horizontal scale value used by this operation.
     * @param gravityScale The gravity scale value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RegisterWaterSector(std::int16_t lotag, std::int16_t hitag,
                             double horizontalScale, double gravityScale);
    /**
     * @brief Handles register ladder sector for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @param climbSpeed The climb speed value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RegisterLadderSector(std::int16_t lotag, std::int16_t hitag,
                              double climbSpeed);
    /**
     * @brief Handles resolve for this object.
     * @param sector Index of the map sector for this position.
     * @return The resolve value.
     */
    Duke3DTraversalProfile Resolve(const BuildSector &sector) const noexcept;
    /**
     * @brief Returns the current current profile.
     * @return Reference to the current current profile.
     */
    const Duke3DTraversalProfile &GetCurrentProfile() const noexcept;

private:
    /**
     * @brief Stores the rule data used by this part of NeoBuild.
     */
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
