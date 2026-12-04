/**
 * @file Duke3DEpisodeSystem.cpp
 * @brief Loads episode and level definitions and tracks map progression, statistics and exit rules.
 */
#include "Duke3DEpisodeSystem.h"

#include "Duke3DDataFile.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <utility>

namespace
{
constexpr std::size_t MaximumEpisodeFileSize = 256u * 1024u;
constexpr std::size_t MaximumLevels = 128;
constexpr std::size_t MaximumExitRules = 256;
constexpr std::uint32_t MaximumParTime = 24u * 60u * 60u;

std::string NormalizeMapName(std::string name)
{
    std::transform(name.begin(), name.end(), name.begin(),
        [](unsigned char value) { return static_cast<char>(std::toupper(value)); });
    return name;
}

bool IsMapName(const std::string &name)
{
    if (name.empty() || name.size() > 64) return false;
    for (unsigned char value : name)
    {
        if (!std::isalnum(value) && value != '_' && value != '-' && value != '.')
            return false;
    }
    return true;
}
}

bool Duke3DEpisodeSystem::Initialize(const BuildGameImports &imports, std::string *error)
{
    if (!imports.fileSystem)
    {
        if (error) *error = "engine file service is not available";
        return false;
    }

    imports_ = &imports;

    levels_.clear();

    exits_.clear();

    startMap_.clear();

    currentMap_.clear();

    pendingMap_.clear();
    stats_ = {};
    stage_ = Stage::Playing;
    transitionPending_ = false;

    std::string source;
    if (!Duke3DReadTextFile(imports, "DUKE3D.EPISODE", source)) return true;
    return Parse(source, error);
}

bool Duke3DEpisodeSystem::LoadFromText(const std::string &source, std::string *error)
{

    levels_.clear();

    exits_.clear();

    startMap_.clear();

    currentMap_.clear();

    pendingMap_.clear();
    stats_ = {};
    stage_ = Stage::Playing;
    transitionPending_ = false;
    return Parse(source, error);
}

void Duke3DEpisodeSystem::Shutdown() noexcept
{
    imports_ = nullptr;

    levels_.clear();

    exits_.clear();

    startMap_.clear();

    currentMap_.clear();

    pendingMap_.clear();
    stats_ = {};
    stage_ = Stage::Playing;
    transitionPending_ = false;
}

void Duke3DEpisodeSystem::BeginLevel(const std::string &mapName) noexcept
{
    currentMap_ = NormalizeMapName(mapName);

    pendingMap_.clear();
    transitionPending_ = false;
    stats_ = {};
    stage_ = Stage::Playing;
}

void Duke3DEpisodeSystem::FixedUpdate(double deltaSeconds) noexcept
{
    if (stage_ != Stage::Playing || !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0)
        return;
    stats_.elapsedSeconds += std::min(deltaSeconds, 1.0);
}

void Duke3DEpisodeSystem::AddKill() noexcept
{
    if (stage_ == Stage::Playing && stats_.kills < 1000000u) ++stats_.kills;
}

void Duke3DEpisodeSystem::AddPickup() noexcept
{
    if (stage_ == Stage::Playing && stats_.pickups < 1000000u) ++stats_.pickups;
}

void Duke3DEpisodeSystem::AddSecret() noexcept
{
    if (stage_ == Stage::Playing && stats_.secrets < 1000000u) ++stats_.secrets;
}

bool Duke3DEpisodeSystem::TryExit(std::int16_t lotag, std::int16_t hitag) noexcept
{
    if (stage_ != Stage::Playing) return false;
    const auto found = std::find_if(exits_.begin(), exits_.end(),
        [lotag, hitag](const ExitRule &rule)
        {
            return rule.lotag == lotag && (rule.hitag == -1 || rule.hitag == hitag);
        });
    if (found == exits_.end()) return false;

    const Level *level = FindLevel(currentMap_);
    if (level)
    {
        pendingMap_ = !found->targetMap.empty() ? found->targetMap :
            (found->secret ? level->secretMap : level->nextMap);
        if (found->secret) AddSecret();
    } else

        pendingMap_.clear();
    stage_ = Stage::Intermission;
    return true;
}

bool Duke3DEpisodeSystem::Continue() noexcept
{
    if (stage_ != Stage::Intermission) return false;
    if (pendingMap_.empty())
    {
        stage_ = Stage::Complete;
        return false;
    }
    transitionPending_ = true;
    return true;
}

bool Duke3DEpisodeSystem::ConsumeTransition(std::string &mapName)
{
    if (!transitionPending_ || pendingMap_.empty()) return false;
    mapName = pendingMap_;

    pendingMap_.clear();
    transitionPending_ = false;
    return true;
}

Duke3DEpisodeSystem::Stage Duke3DEpisodeSystem::GetStage() const noexcept
{
    return stage_;
}

const Duke3DEpisodeSystem::Stats &Duke3DEpisodeSystem::GetStats() const noexcept
{
    return stats_;
}

const Duke3DEpisodeSystem::Level *Duke3DEpisodeSystem::GetCurrentLevel() const noexcept
{
    return FindLevel(currentMap_);
}

const std::string &Duke3DEpisodeSystem::GetCurrentMap() const noexcept
{
    return currentMap_;
}

const std::string &Duke3DEpisodeSystem::GetStartMap() const noexcept
{
    return startMap_;
}

std::size_t Duke3DEpisodeSystem::GetLevelCount() const noexcept
{
    return levels_.size();
}

const Duke3DEpisodeSystem::Level *Duke3DEpisodeSystem::GetLevelAt(
    std::size_t index) const noexcept
{
    return index < levels_.size() ? &levels_[index] : nullptr;
}

const Duke3DEpisodeSystem::Level *Duke3DEpisodeSystem::FindLevel(
    const std::string &mapName) const noexcept
{
    const std::string normalized = NormalizeMapName(mapName);
    const auto found = std::find_if(levels_.begin(), levels_.end(),
        [&normalized](const Level &level) { return level.mapName == normalized; });
    return found == levels_.end() ? nullptr : &*found;
}

bool Duke3DEpisodeSystem::Parse(const std::string &source, std::string *error)
{
    if (source.size() > MaximumEpisodeFileSize)
    {
        if (error) *error = "episode file is larger than 256 KiB";
        return false;
    }


    std::istringstream input(source);
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line))
    {
        ++lineNumber;
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);

        std::istringstream row(line);
        std::string command;
        if (!(row >> command)) continue;

        if (command == "start")
        {
            std::string mapName;
            if (!(row >> mapName) || !IsMapName(mapName))
            {
                if (error) *error = "line " + std::to_string(lineNumber) + ": invalid start map";
                return false;
            }
            startMap_ = NormalizeMapName(mapName);

        } else if (command == "level")
        {
            Level level;
            std::string title;
            std::string nextMap;
            std::string secretMap;
            if (!(row >> level.mapName >> std::quoted(title) >> level.parSeconds >> nextMap >> secretMap) ||

                !IsMapName(level.mapName) || title.empty() || title.size() > 96 ||

                level.parSeconds > MaximumParTime || levels_.size() >= MaximumLevels ||
                (nextMap != "-" && !IsMapName(nextMap)) ||
                (secretMap != "-" && !IsMapName(secretMap)))
            {
                if (error) *error = "line " + std::to_string(lineNumber) + ": invalid level entry";
                return false;
            }
            level.mapName = NormalizeMapName(level.mapName);
            level.title = std::move(title);
            level.nextMap = nextMap == "-" ? std::string{} : NormalizeMapName(nextMap);
            level.secretMap = secretMap == "-" ? std::string{} : NormalizeMapName(secretMap);
            if (FindLevel(level.mapName))
            {
                if (error) *error = "line " + std::to_string(lineNumber) + ": duplicate map entry";
                return false;
            }

            levels_.push_back(std::move(level));

        } else if (command == "exit")
        {
            std::int32_t lotag = 0;
            std::int32_t hitag = -1;
            std::string kind;
            std::string targetMap;
            if (!(row >> lotag >> hitag >> kind) || lotag == 0 ||
                lotag < INT16_MIN || lotag > INT16_MAX || hitag < -1 ||
                hitag > INT16_MAX || (kind != "normal" && kind != "secret") ||

                exits_.size() >= MaximumExitRules)
            {
                if (error) *error = "line " + std::to_string(lineNumber) + ": invalid exit rule";
                return false;
            }
            if (row >> targetMap)
            {
                if (!IsMapName(targetMap))
                {
                    if (error) *error = "line " + std::to_string(lineNumber) + ": invalid exit target map";
                    return false;
                }
                targetMap = NormalizeMapName(targetMap);
            }

            exits_.push_back({ static_cast<std::int16_t>(lotag),
                static_cast<std::int16_t>(hitag), kind == "secret",
                std::move(targetMap) });
        } else
        {
            if (error) *error = "line " + std::to_string(lineNumber) + ": unknown episode setting";
            return false;
        }
    }

    if (startMap_.empty() && !levels_.empty()) startMap_ = levels_.front().mapName;
    if (!startMap_.empty() && !FindLevel(startMap_))
    {
        if (error) *error = "start map does not have a level entry";
        return false;
    }
    for (const ExitRule &exit : exits_)
    {
        if (!exit.targetMap.empty() && !FindLevel(exit.targetMap))
        {
            if (error) *error = "exit target map does not have a level entry";
            return false;
        }
    }
    if (error) error->clear();
    return true;
}

Duke3DEpisodeSystem::SaveState Duke3DEpisodeSystem::CaptureSaveState() const
{
    return { currentMap_, stats_ };
}

bool Duke3DEpisodeSystem::ValidateSaveState(const SaveState &state) const noexcept
{
    return !state.mapName.empty() && NormalizeMapName(state.mapName) == currentMap_ &&
        std::isfinite(state.stats.elapsedSeconds) && state.stats.elapsedSeconds >= 0.0 &&
        state.stats.elapsedSeconds <= 24.0 * 60.0 * 60.0 &&
        state.stats.kills <= 1000000u && state.stats.pickups <= 1000000u &&
        state.stats.secrets <= 1000000u;
}

bool Duke3DEpisodeSystem::RestoreSaveState(const SaveState &state) noexcept
{
    if (!ValidateSaveState(state)) return false;
    stats_ = state.stats;
    stage_ = Stage::Playing;

    pendingMap_.clear();
    transitionPending_ = false;
    return true;
}
