/**
 * @file BuildGameManifest.h
 * @brief Reads the manifest that tells the host which game module and data folder to load.
 */
#pragma once

#include "../Core/BuildExport.h"
#include "../SDK/BuildGame.h"

#include <cstdint>
#include <filesystem>
#include <string>

/**
 * @brief Stores the build game manifest data data used by this part of NeoBuild.
 */
struct BuildGameManifestData
{
    std::string id;
    std::string name;
    std::string version;
    std::filesystem::path module;
    std::filesystem::path contentDirectory;
    std::uint32_t apiVersion = BuildGameApiVersion;
    std::filesystem::path manifestPath;
};

/**
 * @brief Reads the manifest that tells the host which game module and data folder to load.
 */
class BUILD_ENGINE_API BuildGameManifest final
{
public:
    /**
     * @brief Loads the requested data and reports whether it was successful.
     * @param path File path used by this operation.
     * @param manifest Game manifest that describes the module and its data.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Load(const std::filesystem::path &path, BuildGameManifestData &manifest,
              std::string *error = nullptr) const;
};
