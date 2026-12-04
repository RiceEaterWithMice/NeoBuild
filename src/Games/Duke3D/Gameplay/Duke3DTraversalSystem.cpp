/**
 * @file Duke3DTraversalSystem.cpp
 * @brief Handles player movement through water, ladders and other special surfaces.
 */
#include "Duke3DTraversalSystem.h"

#include "Duke3DDataFile.h"
#include "Duke3DPlayerController.h"

#include <Core/BuildWorld.h>

#include <cmath>
#include <sstream>

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
constexpr std::size_t MaximumTraversalFileSize = 64u * 1024u;
constexpr std::size_t MaximumTraversalRules = 256;
}

bool Duke3DTraversalSystem::Initialize(const BuildGameImports &imports,
                                       Duke3DPlayerController &player,
                                       std::string *error)
{
    if (!imports.world)
    {
        if (error) *error = "world service is not available";
        return false;
    }

    imports_ = &imports;
    player_ = &player;
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    waterRules_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    ladderRules_.clear();
    current_ = {};

    std::string source;
    if (!Duke3DReadTextFile(imports, "DUKE3D.TRAVERSAL", source)) return true;
    return LoadFromText(source, error);
}

bool Duke3DTraversalSystem::LoadFromText(const std::string &source, std::string *error)
{
    if (source.size() > MaximumTraversalFileSize)
    {
        if (error) *error = "traversal file is larger than 64 KiB";
        return false;
    }

    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    waterRules_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    ladderRules_.clear();
    /**
     * @brief Handles input for this part of Duke3D.
     * @param source The source value used by this operation.
     * @return The input value.
     */
    std::istringstream input(source);
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line))
    {
        ++lineNumber;
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);
        /**
         * @brief Handles row for this part of Duke3D.
         * @param line The line value used by this operation.
         * @return The row value.
         */
        std::istringstream row(line);
        std::string type;
        if (!(row >> type)) continue;

        std::int32_t lotag = 0;
        std::int32_t hitag = -1;
        if (!(row >> lotag >> hitag) || lotag < INT16_MIN || lotag > INT16_MAX ||
            hitag < -1 || hitag > INT16_MAX)
        {
            if (error) *error = "line " + std::to_string(lineNumber) + ": invalid sector tags";
            /**
             * @brief Handles clear for this part of Duke3D.
             * @return The clear value.
             */
            waterRules_.clear();
            /**
             * @brief Handles clear for this part of Duke3D.
             * @return The clear value.
             */
            ladderRules_.clear();
            return false;
        }

        bool registered = false;
        if (type == "water")
        {
            double horizontalScale = 0.0;
            double gravityScale = 0.0;
            if (!(row >> horizontalScale >> gravityScale))
            {
                if (error) *error = "line " + std::to_string(lineNumber) + ": water needs movement and gravity scales";
                return false;
            }
            registered = RegisterWaterSector(static_cast<std::int16_t>(lotag),
                static_cast<std::int16_t>(hitag), horizontalScale, gravityScale);
        /**
         * @brief Handles if for this part of Duke3D.
         * @param type Damage or event type to apply.
         * @return The if value.
         */
        } else if (type == "ladder")
        {
            double climbSpeed = 0.0;
            if (!(row >> climbSpeed))
            {
                if (error) *error = "line " + std::to_string(lineNumber) + ": ladder needs a climb speed";
                return false;
            }
            registered = RegisterLadderSector(static_cast<std::int16_t>(lotag),
                static_cast<std::int16_t>(hitag), climbSpeed);
        } else
        {
            if (error) *error = "line " + std::to_string(lineNumber) + ": unknown traversal rule";
            return false;
        }

        std::string extra;
        if (row >> extra) registered = false;
        if (!registered)
        {
            if (error) *error = "line " + std::to_string(lineNumber) + ": invalid traversal rule";
            return false;
        }
    }

    if (error) error->clear();
    return true;
}

void Duke3DTraversalSystem::Shutdown() noexcept
{
    imports_ = nullptr;
    player_ = nullptr;
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    waterRules_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    ladderRules_.clear();
    current_ = {};
}

void Duke3DTraversalSystem::FixedUpdate() noexcept
{
    current_ = {};
    if (!imports_ || !imports_->world || !player_) return;
    const std::int32_t sectorIndex = imports_->world->camera.sector;
    if (sectorIndex < 0 || static_cast<std::size_t>(sectorIndex) >= imports_->world->sectors.size())
    {
        /**
         * @brief Sets the movement rules used for water, ladders and other special surfaces.
         * @param current_ The current_ value used by this operation.
         * @return The set traversal profile value.
         */
        player_->SetTraversalProfile(current_);
        return;
    }

    current_ = Resolve(imports_->world->sectors[static_cast<std::size_t>(sectorIndex)]);
    /**
     * @brief Sets the movement rules used for water, ladders and other special surfaces.
     * @param current_ The current_ value used by this operation.
     * @return The set traversal profile value.
     */
    player_->SetTraversalProfile(current_);
}

bool Duke3DTraversalSystem::RegisterWaterSector(std::int16_t lotag, std::int16_t hitag,
                                                double horizontalScale,
                                                double gravityScale)
{
    if (lotag == 0 || !std::isfinite(horizontalScale) || horizontalScale <= 0.0 ||
        /**
         * @brief Handles isfinite for this part of Duke3D.
         * @param gravityScale The gravity scale value used by this operation.
         * @return The isfinite value.
         */
        horizontalScale > 1.0 || !std::isfinite(gravityScale) ||
        gravityScale < 0.0 || gravityScale > 1.0 ||
        /**
         * @brief Handles size for this part of Duke3D.
         * @return The size value.
         */
        waterRules_.size() + ladderRules_.size() >= MaximumTraversalRules)
        return false;

    Rule rule;
    rule.lotag = lotag;
    rule.hitag = hitag;
    rule.profile.underwater = true;
    rule.profile.horizontalScale = horizontalScale;
    rule.profile.gravityScale = gravityScale;
    /**
     * @brief Handles push_back for this part of Duke3D.
     * @param rule The rule value used by this operation.
     * @return The push_back value.
     */
    waterRules_.push_back(rule);
    return true;
}

bool Duke3DTraversalSystem::RegisterLadderSector(std::int16_t lotag, std::int16_t hitag,
                                                 double climbSpeed)
{
    if (lotag == 0 || !std::isfinite(climbSpeed) || climbSpeed <= 0.0 ||
        /**
         * @brief Handles size for this part of Duke3D.
         * @return The size value.
         */
        climbSpeed > 10000.0 || waterRules_.size() + ladderRules_.size() >= MaximumTraversalRules)
        return false;

    Rule rule;
    rule.lotag = lotag;
    rule.hitag = hitag;
    rule.profile.onLadder = true;
    rule.profile.climbSpeed = climbSpeed;
    /**
     * @brief Handles push_back for this part of Duke3D.
     * @param rule The rule value used by this operation.
     * @return The push_back value.
     */
    ladderRules_.push_back(rule);
    return true;
}

Duke3DTraversalProfile Duke3DTraversalSystem::Resolve(const BuildSector &sector) const noexcept
{
    for (auto iterator = ladderRules_.rbegin(); iterator != ladderRules_.rend(); ++iterator)
        if (iterator->lotag == sector.lotag &&
            (iterator->hitag == -1 || iterator->hitag == sector.hitag))
            return iterator->profile;

    for (auto iterator = waterRules_.rbegin(); iterator != waterRules_.rend(); ++iterator)
        if (iterator->lotag == sector.lotag &&
            (iterator->hitag == -1 || iterator->hitag == sector.hitag))
            return iterator->profile;

    // Duke3D uses sector lotag 2 for underwater movement. Keep this native
    // map behavior available even when no optional traversal file is present.
    if (sector.lotag == 2)
    {
        Duke3DTraversalProfile profile;
        profile.underwater = true;
        return profile;
    }

    return {};
}

/**
 * @brief Returns the current current profile.
 * @return The get current profile value.
 */
const Duke3DTraversalProfile &Duke3DTraversalSystem::GetCurrentProfile() const noexcept
{
    return current_;
}
