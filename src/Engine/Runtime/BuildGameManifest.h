#pragma once

#include "../Core/BuildExport.h"
#include "../SDK/BuildGame.h"

#include <cstdint>
#include <filesystem>
#include <string>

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

class BUILD_ENGINE_API BuildGameManifest final
{
public:
    bool Load(const std::filesystem::path &path, BuildGameManifestData &manifest,
              std::string *error = nullptr) const;
};
