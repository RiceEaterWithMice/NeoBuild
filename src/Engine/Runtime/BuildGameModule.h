#pragma once

#include "../SDK/BuildGame.h"

#include <filesystem>
#include <string>

struct BuildEngineImports;

class BUILD_ENGINE_API BuildGameModule final
{
public:
    BuildGameModule() = default;
    ~BuildGameModule();

    BuildGameModule(const BuildGameModule &) = delete;
    BuildGameModule &operator=(const BuildGameModule &) = delete;
    BuildGameModule(BuildGameModule &&) = delete;
    BuildGameModule &operator=(BuildGameModule &&) = delete;

    bool Load(const std::filesystem::path &path,
              const BuildEngineImports &imports,
              std::string *error = nullptr);
    void Unload() noexcept;

    bool IsLoaded() const noexcept;
    BuildGame *GetGame() noexcept;
    const BuildGame *GetGame() const noexcept;
    const char *GetName() const noexcept;
    const BuildGameImports &GetImports() const noexcept;
    const char *GetVersion() const noexcept;
    const std::filesystem::path &GetPath() const noexcept;

private:
    void *library_ = nullptr;
    const BuildGameExports *exports_ = nullptr;
    BuildGame *game_ = nullptr;
    std::filesystem::path path_;
    BuildGameImports gameImports_;
    std::string name_;
    std::string version_;
    bool gameInitialized_ = false;
};
