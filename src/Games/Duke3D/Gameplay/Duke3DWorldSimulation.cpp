/**
 * @file Duke3DWorldSimulation.cpp
 * @brief Updates the parts of the map that change while the game is running.
 */
#include "Duke3DWorldSimulation.h"

#include "Duke3DDataFile.h"
#include "Duke3DPlayerController.h"
#include "Duke3DWorldInteraction.h"
#include "Duke3DMapEventSystem.h"

#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>
#include <Audio/BuildAudio.h>

#include <algorithm>
#include <climits>
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>

bool Duke3DWorldSimulation::Initialize(const BuildGameImports &imports,
                                       Duke3DPlayerController &player,
                                       Duke3DWorldInteraction &interactions,
                                          Duke3DSoundBank *sounds)
{
    if (!imports.world || !imports.geometry) return false;

    imports_ = &imports;
    player_ = &player;
    interactions_ = &interactions;
    sounds_ = sounds;
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    rules_.clear();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    wallMotions_.clear();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    hazardCooldowns_.clear();

    std::string text;
    if (!Duke3DReadTextFile(imports, "DUKE3D.WORLD", text)) return true;

    /**
     * @brief Handles input for this part of the game.
     * @param text The text value used by this operation.
     * @return The input value.
     */
    std::istringstream input(text);
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line))
    {
        ++lineNumber;
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);
        /**
         * @brief Handles row for this part of the game.
         * @param line The line value used by this operation.
         * @return The row value.
         */
        std::istringstream row(line);
        std::string type;
        Rule rule;
        if (!(row >> type)) continue;
        if (!(row >> rule.lotag >> rule.hitag))
        {
            std::cerr << "Duke3D: invalid world rule at line " << lineNumber << '\n';
            continue;
        }

        bool valid = false;
        if (type == "wall")
        {
            rule.type = RuleType::WallMover;
            valid = static_cast<bool>(row >> rule.wallIndex >> rule.moveX >>
                                      rule.moveY >> rule.speed);
            if (valid && rule.wallIndex >= 0 &&
                static_cast<std::size_t>(rule.wallIndex) < imports.world->walls.size())
            {
                const BuildWall &wall = imports.world->walls[static_cast<std::size_t>(rule.wallIndex)];
                if (wall.point2 < imports.world->walls.size())
                {
                    rule.endWallIndex = static_cast<std::int32_t>(wall.point2);
                    rule.startX = wall.x;
                    rule.startY = wall.y;
                    const BuildWall &end = imports.world->walls[wall.point2];
                    rule.endX = end.x;
                    rule.endY = end.y;
                } else valid = false;
            } else valid = false;
            valid = valid && std::isfinite(rule.moveX) && std::isfinite(rule.moveY) &&
                std::isfinite(rule.speed) && rule.speed > 0.0 &&
                (std::abs(rule.moveX) + std::abs(rule.moveY) > 0.0);
        /**
         * @brief Handles if for this part of the game.
         * @param type Damage or event type to apply.
         * @return The if value.
         */
        } else if (type == "transport")
        {
            rule.type = RuleType::Transporter;
            valid = static_cast<bool>(row >> rule.destinationSector >>
                rule.destination.x >> rule.destination.y >> rule.destination.z >> rule.angle);
            valid = valid && rule.destinationSector >= 0 &&
                static_cast<std::size_t>(rule.destinationSector) < imports.world->sectors.size() &&
                std::isfinite(rule.destination.x) && std::isfinite(rule.destination.y) &&
                std::isfinite(rule.destination.z);
        /**
         * @brief Handles if for this part of the game.
         * @param type Damage or event type to apply.
         * @return The if value.
         */
        } else if (type == "hazard")
        {
            rule.type = RuleType::Hazard;
            valid = static_cast<bool>(row >> rule.damage >> rule.interval);
            valid = valid && rule.damage > 0 && std::isfinite(rule.interval) &&
                rule.interval >= 0.05 && rule.interval <= 60.0;
        }

        if (!valid || rule.lotag == 0)
        {
            std::cerr << "Duke3D: ignored invalid world rule at line " << lineNumber << '\n';
            continue;
        }
        /**
         * @brief Handles push_back for this part of the game.
         * @param rule The rule value used by this operation.
         * @return The push_back value.
         */
        rules_.push_back(rule);
        /**
         * @brief Handles push_back for this part of the game.
         * @return The push_back value.
         */
        hazardCooldowns_.push_back(0.0);
    }
    return true;
}

void Duke3DWorldSimulation::Shutdown() noexcept
{
    mapEvents_ = nullptr;
    imports_ = nullptr;
    player_ = nullptr;
    interactions_ = nullptr;
    sounds_ = nullptr;
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    rules_.clear();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    wallMotions_.clear();
    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    hazardCooldowns_.clear();
}

void Duke3DWorldSimulation::SetMapEventSystem(
    Duke3DMapEventSystem *mapEvents) noexcept
{
    mapEvents_ = mapEvents;
}

bool Duke3DWorldSimulation::RegisterWallMover(std::int16_t lotag,
                                              std::int16_t hitag,
                                              std::int32_t wallIndex,
                                              double moveX, double moveY,
                                              double speed)
{
    if (!imports_ || !imports_->world || !imports_->geometry || lotag == 0 ||
        wallIndex < 0 || static_cast<std::size_t>(wallIndex) >= imports_->world->walls.size() ||
        /**
         * @brief Handles isfinite for this part of the game.
         * @param moveX The move x value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(moveX) || !std::isfinite(moveY) ||
        /**
         * @brief Handles isfinite for this part of the game.
         * @param speed The speed value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(speed) || speed <= 0.0 ||
        std::abs(moveX) + std::abs(moveY) <= 0.0)
        return false;

    const BuildWall &wall = imports_->world->walls[static_cast<std::size_t>(wallIndex)];
    if (wall.point2 >= imports_->world->walls.size()) return false;
    const BuildWall &end = imports_->world->walls[wall.point2];
    Rule rule;
    rule.type = RuleType::WallMover;
    rule.lotag = lotag;
    rule.hitag = hitag;
    rule.wallIndex = wallIndex;
    rule.endWallIndex = static_cast<std::int32_t>(wall.point2);
    rule.startX = wall.x;
    rule.startY = wall.y;
    rule.endX = end.x;
    rule.endY = end.y;
    rule.moveX = moveX;
    rule.moveY = moveY;
    rule.speed = speed;
    /**
     * @brief Handles push_back for this part of the game.
     * @param rule The rule value used by this operation.
     * @return The push_back value.
     */
    rules_.push_back(rule);
    /**
     * @brief Handles push_back for this part of the game.
     * @return The push_back value.
     */
    hazardCooldowns_.push_back(0.0);
    return true;
}

bool Duke3DWorldSimulation::RegisterTransporter(std::int16_t lotag,
                                                std::int16_t hitag,
                                                const BuildVector3 &destination,
                                                std::int32_t destinationSector,
                                                std::int32_t angle)
{
    if (!imports_ || !imports_->world || !imports_->geometry || lotag == 0 ||
        destinationSector < 0 || static_cast<std::size_t>(destinationSector) >= imports_->world->sectors.size() ||
        /**
         * @brief Handles isfinite for this part of the game.
         * @param x The x value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(destination.x) || !std::isfinite(destination.y) ||
        /**
         * @brief Handles isfinite for this part of the game.
         * @param z The z value used by this operation.
         * @return The isfinite value.
         */
        !std::isfinite(destination.z))
        return false;

    Rule rule;
    rule.type = RuleType::Transporter;
    rule.lotag = lotag;
    rule.hitag = hitag;
    rule.destination = destination;
    rule.destinationSector = destinationSector;
    rule.angle = angle & 2047;
    /**
     * @brief Handles push_back for this part of the game.
     * @param rule The rule value used by this operation.
     * @return The push_back value.
     */
    rules_.push_back(rule);
    /**
     * @brief Handles push_back for this part of the game.
     * @return The push_back value.
     */
    hazardCooldowns_.push_back(0.0);
    return true;
}

bool Duke3DWorldSimulation::RegisterHazard(std::int16_t lotag,
                                           std::int16_t hitag,
                                           std::int32_t damage,
                                           double interval)
{
    if (lotag == 0 || damage <= 0 || !std::isfinite(interval) ||
        interval < 0.05 || interval > 60.0)
        return false;

    Rule rule;
    rule.type = RuleType::Hazard;
    rule.lotag = lotag;
    rule.hitag = hitag;
    rule.damage = damage;
    rule.interval = interval;
    /**
     * @brief Handles push_back for this part of the game.
     * @param rule The rule value used by this operation.
     * @return The push_back value.
     */
    rules_.push_back(rule);
    /**
     * @brief Handles push_back for this part of the game.
     * @return The push_back value.
     */
    hazardCooldowns_.push_back(0.0);
    return true;
}

bool Duke3DWorldSimulation::Interact()
{
    if (!imports_ || !imports_->world || !imports_->geometry) return false;
    const BuildCamera &camera = imports_->world->camera;
    const BuildNearTagResult tag = imports_->geometry->FindNearTag(
        camera.position, camera.sector, camera.angle, 1024.0, 0x07u);
    return tag.found && ActivateByTag(tag.lotag, tag.hitag);
}

bool Duke3DWorldSimulation::ActivateByTag(std::int16_t lotag, std::int16_t hitag)
{
    if (!imports_ || !imports_->world) return false;
    bool activated = interactions_ && interactions_->ActivateByTag(lotag, hitag);
    for (std::size_t index = 0; index < rules_.size(); ++index)
    {
        const Rule &rule = rules_[index];
        if (rule.lotag != lotag || (hitag != -1 && rule.hitag != hitag)) continue;
        activated = ActivateRule(index) || activated;
    }
    if (activated && mapEvents_) mapEvents_->OnTagActivated(lotag, hitag);
    return activated;
}

bool Duke3DWorldSimulation::ActivateRule(std::size_t ruleIndex)
{
    if (ruleIndex >= rules_.size()) return false;
    const Rule &rule = rules_[ruleIndex];
    if (rule.type == RuleType::Transporter)
        return player_ && player_->TeleportTo(rule.destination,
            rule.destinationSector, rule.angle);

    if (rule.type != RuleType::WallMover) return false;
    auto found = std::find_if(wallMotions_.begin(), wallMotions_.end(),
        [ruleIndex](const WallMotion &motion) { return motion.ruleIndex == ruleIndex; });
    if (found == wallMotions_.end())
    {
        /**
         * @brief Handles push_back for this part of the game.
         * @return The push_back value.
         */
        wallMotions_.push_back({ static_cast<std::uint32_t>(ruleIndex), 0.0, 1.0 });
    } else
    {
        found->targetProgress = found->targetProgress > 0.5 ? 0.0 : 1.0;
    }
    return true;
}

void Duke3DWorldSimulation::FixedUpdate(double deltaSeconds)
{
    if (!imports_ || !imports_->world || !imports_->geometry || !player_ ||
        /**
         * @brief Handles isfinite for this part of the game.
         * @param deltaSeconds Elapsed time in seconds for this update.
         * @return The isfinite value.
         */
        !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0)
        return;
    const double step = std::clamp(deltaSeconds, 0.0, 0.1);

    for (WallMotion &motion : wallMotions_)
    {
        if (motion.ruleIndex >= rules_.size()) continue;
        const Rule &rule = rules_[motion.ruleIndex];
        const double distance = std::sqrt(rule.moveX * rule.moveX + rule.moveY * rule.moveY);
        const double amount = (rule.speed / std::max(distance, 1.0)) * step;
        const double difference = motion.targetProgress - motion.progress;
        motion.progress += std::clamp(difference, -amount, amount);
        if (std::abs(motion.targetProgress - motion.progress) < 0.0001)
            motion.progress = motion.targetProgress;
        /**
         * @brief Sets the wall progress to the value supplied by the caller.
         * @param rule The rule value used by this operation.
         * @param progress The progress value used by this operation.
         * @return The set wall progress value.
         */
        SetWallProgress(rule, motion.progress);
    }

    const BuildCamera &camera = imports_->world->camera;
    if (camera.sector < 0 || static_cast<std::size_t>(camera.sector) >= imports_->world->sectors.size())
        return;
    const BuildSector &sector = imports_->world->sectors[static_cast<std::size_t>(camera.sector)];
    for (std::size_t index = 0; index < rules_.size(); ++index)
    {
        const Rule &rule = rules_[index];
        if (rule.type != RuleType::Hazard || rule.lotag != sector.lotag ||
            (rule.hitag != -1 && rule.hitag != sector.hitag))
            continue;
        hazardCooldowns_[index] = std::max(0.0, hazardCooldowns_[index] - step);
        if (hazardCooldowns_[index] <= 0.0)
        {
            /**
             * @brief Handles damage for this part of the game.
             * @param damage The damage value used by this operation.
             * @param Fire The fire value used by this operation.
             * @return The damage value.
             */
            player_->Damage(rule.damage, Duke3DDamageType::Fire);
            if (sounds_) sounds_->Play("player_pain");
            hazardCooldowns_[index] = rule.interval;
        }
    }
}

bool Duke3DWorldSimulation::SetWallProgress(const Rule &rule, double progress) noexcept
{
    if (!imports_ || !imports_->geometry || rule.wallIndex < 0 || rule.endWallIndex < 0)
        return false;
    const double offsetX = rule.moveX * progress;
    const double offsetY = rule.moveY * progress;
    const auto clampInt = [](double value)
    {
        return static_cast<std::int32_t>(std::clamp(value,
            static_cast<double>(INT32_MIN), static_cast<double>(INT32_MAX)));
    };
    const bool first = imports_->geometry->MoveWallPoint(rule.wallIndex,
        /**
         * @brief Handles clamp int for this part of the game.
         * @param offsetX The offset x value used by this operation.
         * @return The clamp int value.
         */
        clampInt(static_cast<double>(rule.startX) + offsetX),
        /**
         * @brief Handles clamp int for this part of the game.
         * @param offsetY The offset y value used by this operation.
         * @return The clamp int value.
         */
        clampInt(static_cast<double>(rule.startY) + offsetY));
    const bool second = imports_->geometry->MoveWallPoint(rule.endWallIndex,
        /**
         * @brief Handles clamp int for this part of the game.
         * @param offsetX The offset x value used by this operation.
         * @return The clamp int value.
         */
        clampInt(static_cast<double>(rule.endX) + offsetX),
        /**
         * @brief Handles clamp int for this part of the game.
         * @param offsetY The offset y value used by this operation.
         * @return The clamp int value.
         */
        clampInt(static_cast<double>(rule.endY) + offsetY));
    return first && second;
}

std::size_t Duke3DWorldSimulation::GetActiveWallMoverCount() const noexcept
{
    return static_cast<std::size_t>(std::count_if(wallMotions_.begin(), wallMotions_.end(),
        [](const WallMotion &motion) {
            return std::abs(motion.targetProgress - motion.progress) > 0.0001;
        }));
}

Duke3DWorldSimulation::SaveState Duke3DWorldSimulation::CaptureSaveState() const
{
    SaveState state;
    /**
     * @brief Handles reserve for this part of the game.
     * @return The reserve value.
     */
    state.wallMotions.reserve(wallMotions_.size());
    for (const WallMotion &motion : wallMotions_)
        /**
         * @brief Handles push_back for this part of the game.
         * @return The push_back value.
         */
        state.wallMotions.push_back({ motion.ruleIndex, motion.progress, motion.targetProgress });
    state.hazardCooldowns = hazardCooldowns_;
    return state;
}

std::vector<Duke3DWorldSimulation::WallMotionSaveState>
Duke3DWorldSimulation::CaptureWallMotionState() const
{
    return CaptureSaveState().wallMotions;
}

bool Duke3DWorldSimulation::ValidateSaveState(const SaveState &state) const noexcept
{
    if (state.wallMotions.size() > rules_.size() ||
        /**
         * @brief Handles size for this part of the game.
         * @return The size value.
         */
        state.hazardCooldowns.size() != rules_.size())
        return false;
    for (double cooldown : state.hazardCooldowns)
        if (!std::isfinite(cooldown) || cooldown < 0.0 || cooldown > 60.0)
            return false;
    for (const WallMotionSaveState &motion : state.wallMotions)
    {
        if (motion.ruleIndex >= rules_.size() ||
            rules_[motion.ruleIndex].type != RuleType::WallMover ||
            /**
             * @brief Handles isfinite for this part of the game.
             * @param progress The progress value used by this operation.
             * @return The isfinite value.
             */
            !std::isfinite(motion.progress) || motion.progress < 0.0 || motion.progress > 1.0 ||
            /**
             * @brief Handles isfinite for this part of the game.
             * @param targetProgress The target progress value used by this operation.
             * @return The isfinite value.
             */
            !std::isfinite(motion.targetProgress) ||
            (motion.targetProgress != 0.0 && motion.targetProgress != 1.0))
            return false;
    }
    return true;
}

bool Duke3DWorldSimulation::RestoreSaveState(const SaveState &state) noexcept
{
    if (!ValidateSaveState(state)) return false;

    /**
     * @brief Handles clear for this part of the game.
     * @return The clear value.
     */
    wallMotions_.clear();
    /**
     * @brief Handles reserve for this part of the game.
     * @return The reserve value.
     */
    wallMotions_.reserve(state.wallMotions.size());
    for (const WallMotionSaveState &saved : state.wallMotions)
    {
        if (!SetWallProgress(rules_[saved.ruleIndex], saved.progress)) return false;
        /**
         * @brief Handles push_back for this part of the game.
         * @return The push_back value.
         */
        wallMotions_.push_back({ saved.ruleIndex, saved.progress, saved.targetProgress });
    }
    hazardCooldowns_ = state.hazardCooldowns;
    return true;
}
