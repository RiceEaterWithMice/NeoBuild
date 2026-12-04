/**
 * @file BuildMapManager.h
 * @brief Defines the loader and writer for BUILD map files.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <filesystem>

/**
 * @brief Loads BUILD map files into BuildWorld and writes edited world data back to disk.
 */

class BUILD_ENGINE_API BuildMapManager : public BuildModule
{
public:
    /**
     * @brief Reads a BUILD map file and replaces the map data in BuildWorld.
     * @param path File path used for this operation.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Load(const std::filesystem::path &path);
    /**
     * @brief Writes the current BuildWorld map as a BUILD map file.
     * @param path File path used for this operation.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Save(const std::filesystem::path &path) const;
};
