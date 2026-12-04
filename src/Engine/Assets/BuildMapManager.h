/**
 * @file BuildMapManager.h
 * @brief Loads and saves map data in the shared world.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <filesystem>

/**
 * @brief Loads and saves map data in the shared world.
 */
class BUILD_ENGINE_API BuildMapManager : public BuildModule
{
public:
    /**
     * @brief Handles load for this object.
     * @param path File path used for this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Load(const std::filesystem::path &path);
    /**
     * @brief Handles save for this object.
     * @param path File path used for this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Save(const std::filesystem::path &path) const;
};
