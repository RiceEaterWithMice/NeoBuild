/**
 * @file Duke3DWorldInteraction.cpp
 * @brief Finds nearby switches and doors and applies the matching Duke3D world interaction.
 */
#include "Duke3DWorldInteraction.h"

#include "Duke3DDataFile.h"

#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>

bool Duke3DWorldInteraction::Initialize(const BuildGameImports &imports)
{
    if (!imports.world || !imports.geometry) return false;

    imports_ = &imports;

    rules_.clear();

    motions_.clear();

    std::string definitionText;
    if (!Duke3DReadTextFile(imports, "DUKE3D.INTERACTIONS", definitionText))
        return true;


    std::istringstream input(definitionText);
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line))
    {
        ++lineNumber;
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);


        std::istringstream row(line);
        Rule rule;
        std::string surface;
        if (!(row >> rule.lotag)) continue;
        if (!(row >> rule.hitag >> surface >> rule.openPosition >> rule.speed))
        {
            std::cerr << "Duke3D: invalid interaction at line "
                      << lineNumber << '\n';
            continue;
        }

        if (surface == "ceiling") rule.surface = Surface::Ceiling;

        else if (surface == "floor") rule.surface = Surface::Floor;
        else
        {
            std::cerr << "Duke3D: unknown interaction surface at line "
                      << lineNumber << '\n';
            continue;
        }

        if (rule.lotag == 0 || rule.speed <= 0.0 ||

            !std::isfinite(rule.speed) || !std::isfinite(rule.openPosition))
        {
            std::cerr << "Duke3D: ignored invalid interaction at line "
                      << lineNumber << '\n';
            continue;
        }

        rules_.push_back(rule);
    }

    return true;
}

bool Duke3DWorldInteraction::RegisterRule(std::int16_t lotag,
                                           std::int16_t hitag,
                                           bool moveCeiling,
                                           double openPosition,
                                           double speed)
{
    if (lotag == 0 || !std::isfinite(openPosition) ||

        !std::isfinite(speed) || speed <= 0.0)
        return false;

    Rule rule;
    rule.lotag = lotag;
    rule.hitag = hitag;
    rule.surface = moveCeiling ? Surface::Ceiling : Surface::Floor;
    rule.openPosition = openPosition;
    rule.speed = speed;

    rules_.push_back(rule);
    return true;
}

void Duke3DWorldInteraction::Shutdown() noexcept
{
    imports_ = nullptr;

    rules_.clear();

    motions_.clear();
}

bool Duke3DWorldInteraction::Interact()
{
    if (!imports_ || !imports_->world || !imports_->geometry) return false;

    const BuildCamera &camera = imports_->world->camera;
    const BuildNearTagResult tag = imports_->geometry->FindNearTag(
        camera.position, camera.sector, camera.angle, 1024.0, 0x06u);
    if (!tag.found) return false;
    return ActivateTag(tag);
}

bool Duke3DWorldInteraction::ActivateByTag(std::int16_t lotag, std::int16_t hitag)
{
    if (!imports_ || !imports_->world) return false;
    const BuildWorld &world = *imports_->world;

    for (std::size_t index = 0; index < world.sectors.size(); ++index)
    {
        const BuildSector &sector = world.sectors[index];
        if (sector.lotag != lotag || (hitag != -1 && sector.hitag != hitag)) continue;
        BuildNearTagResult tag;
        tag.found = true;
        tag.sector = static_cast<std::int32_t>(index);
        tag.lotag = lotag;
        tag.hitag = hitag;
        if (ActivateTag(tag)) return true;
    }

    for (std::size_t index = 0; index < world.walls.size(); ++index)
    {
        const BuildWall &wall = world.walls[index];
        if (wall.lotag != lotag || (hitag != -1 && wall.hitag != hitag)) continue;
        BuildNearTagResult tag;
        tag.found = true;
        tag.wall = static_cast<std::int32_t>(index);
        tag.sector = imports_->geometry->FindSectorOfWall(static_cast<std::int32_t>(index));
        tag.lotag = lotag;
        tag.hitag = hitag;
        if (ActivateTag(tag)) return true;
    }

    for (std::size_t index = 0; index < world.sprites.size(); ++index)
    {
        const BuildSprite &sprite = world.sprites[index];
        if (sprite.lotag != lotag || (hitag != -1 && sprite.hitag != hitag)) continue;
        BuildNearTagResult tag;
        tag.found = true;
        tag.sprite = static_cast<std::int32_t>(index);
        tag.sector = sprite.sector;
        tag.lotag = lotag;
        tag.hitag = hitag;
        if (ActivateTag(tag)) return true;
    }

    return false;
}

bool Duke3DWorldInteraction::ActivateTag(const BuildNearTagResult &tag)
{
    if (!imports_ || !imports_->world) return false;

    const std::int32_t sectorIndex = FindTargetSector(tag);
    if (sectorIndex < 0 || static_cast<std::size_t>(sectorIndex) >= imports_->world->sectors.size())
        return false;

    const BuildSector &sector = imports_->world->sectors[static_cast<std::size_t>(sectorIndex)];
    bool activated = false;
    for (const Rule &rule : rules_)
    {
        if (rule.lotag != tag.lotag ||
            (rule.hitag != tag.hitag && rule.hitag != -1))
            continue;
        if (rule.surface == Surface::Ceiling && rule.openPosition >= sector.floorZ - 256.0)
            continue;
        if (rule.surface == Surface::Floor && rule.openPosition <= sector.ceilingZ + 256.0)
            continue;

        auto motion = std::find_if(motions_.begin(), motions_.end(),
            [sectorIndex, &rule](const Motion &candidate)
            {
                return candidate.sector == sectorIndex && candidate.surface == rule.surface;
            });

        if (motion == motions_.end())
        {
            Motion created;
            created.sector = sectorIndex;
            created.surface = rule.surface;
            created.closedPosition = GetSurfacePosition(sectorIndex, rule.surface);
            created.openPosition = rule.openPosition;
            created.targetPosition = rule.openPosition;
            created.speed = rule.speed;

            motions_.push_back(created);
        } else
        {
            // Activating the same tag again sends each moving surface back.
            const bool isOpening = std::abs(motion->targetPosition - motion->openPosition) < 0.001;
            motion->targetPosition = isOpening ? motion->closedPosition : motion->openPosition;
            motion->speed = rule.speed;
        }
        activated = true;
    }
    return activated;
}

void Duke3DWorldInteraction::FixedUpdate(double deltaSeconds)
{
    if (!imports_ || !imports_->world || deltaSeconds <= 0.0) return;
    const double step = std::clamp(deltaSeconds, 0.0, 0.1);

    for (Motion &motion : motions_)
    {
        const double current = GetSurfacePosition(motion.sector, motion.surface);
        const double difference = motion.targetPosition - current;
        if (std::abs(difference) <= 0.5)
        {

            SetSurfacePosition(motion.sector, motion.surface, motion.targetPosition);
            continue;
        }

        const double amount = motion.speed * step;
        const double next = current + std::clamp(difference, -amount, amount);

        SetSurfacePosition(motion.sector, motion.surface, next);
    }
}

bool Duke3DWorldInteraction::HasActiveMotion() const noexcept
{
    for (const Motion &motion : motions_)
    {
        const double current = GetSurfacePosition(motion.sector, motion.surface);
        if (std::abs(current - motion.targetPosition) > 0.5) return true;
    }
    return false;
}

std::vector<Duke3DWorldInteraction::MotionSaveState>
Duke3DWorldInteraction::CaptureSaveState() const
{
    std::vector<MotionSaveState> state;

    state.reserve(motions_.size());
    for (const Motion &motion : motions_)
    {

        state.push_back({ motion.sector, motion.surface == Surface::Ceiling,
            motion.closedPosition, motion.openPosition, motion.targetPosition, motion.speed });
    }
    return state;
}

bool Duke3DWorldInteraction::RestoreSaveState(
    const std::vector<MotionSaveState> &state) noexcept
{
    if (!imports_ || !imports_->world ||

        state.size() > imports_->world->sectors.size() * 2u)
        return false;

    for (const MotionSaveState &saved : state)
    {
        if (saved.sector < 0 ||
            static_cast<std::size_t>(saved.sector) >= imports_->world->sectors.size() ||

            !std::isfinite(saved.closedPosition) || !std::isfinite(saved.openPosition) ||

            !std::isfinite(saved.targetPosition) || !std::isfinite(saved.speed) ||
            saved.speed <= 0.0)
            return false;
    }


    motions_.clear();

    motions_.reserve(state.size());
    for (const MotionSaveState &saved : state)
    {
        Motion motion;
        motion.sector = saved.sector;
        motion.surface = saved.ceiling ? Surface::Ceiling : Surface::Floor;
        motion.closedPosition = saved.closedPosition;
        motion.openPosition = saved.openPosition;
        motion.targetPosition = saved.targetPosition;
        motion.speed = saved.speed;

        motions_.push_back(motion);
    }
    return true;
}

const Duke3DWorldInteraction::Rule *Duke3DWorldInteraction::FindRule(
    std::int16_t lotag, std::int16_t hitag) const noexcept
{
    for (const Rule &rule : rules_)
        if (rule.lotag == lotag && (rule.hitag == hitag || rule.hitag == -1))
            return &rule;
    return nullptr;
}

std::int32_t Duke3DWorldInteraction::FindTargetSector(
    const BuildNearTagResult &tag) const noexcept
{
    if (!imports_ || !imports_->world) return -1;

    if (tag.wall >= 0 && static_cast<std::size_t>(tag.wall) < imports_->world->walls.size())
    {
        const BuildWall &wall = imports_->world->walls[static_cast<std::size_t>(tag.wall)];
        if (wall.nextSector >= 0) return wall.nextSector;
    }

    if (tag.sprite >= 0 && static_cast<std::size_t>(tag.sprite) < imports_->world->sprites.size())
        return imports_->world->sprites[static_cast<std::size_t>(tag.sprite)].sector;

    return tag.sector;
}

double Duke3DWorldInteraction::GetSurfacePosition(std::int32_t sector,
                                                   Surface surface) const noexcept
{
    if (!imports_ || !imports_->world || sector < 0 ||
        static_cast<std::size_t>(sector) >= imports_->world->sectors.size())
        return 0.0;

    const BuildSector &entry = imports_->world->sectors[static_cast<std::size_t>(sector)];
    return surface == Surface::Ceiling ? entry.ceilingZ : entry.floorZ;
}

void Duke3DWorldInteraction::SetSurfacePosition(std::int32_t sector,
                                                Surface surface,
                                                double position) noexcept
{
    if (!imports_ || !imports_->world || sector < 0 ||
        static_cast<std::size_t>(sector) >= imports_->world->sectors.size())
        return;

    BuildSector &entry = imports_->world->sectors[static_cast<std::size_t>(sector)];
    const std::int32_t value = static_cast<std::int32_t>(std::lround(position));
    if (surface == Surface::Ceiling) entry.ceilingZ = value;
    else entry.floorZ = value;
}
