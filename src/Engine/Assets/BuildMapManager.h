#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <filesystem>

class BUILD_ENGINE_API BuildMapManager : public BuildModule
{
public:
    bool Load(const std::filesystem::path &path);
    bool Save(const std::filesystem::path &path) const;
};
