/**
 * @file BuildGameModule.h
 * @brief Loads and unloads a game module through its exported SDK entry point.
 */
#pragma once

#include "../SDK/BuildGame.h"

#include <filesystem>
#include <string>

struct BuildEngineImports;

/**
 * @brief Loads and unloads a game module through its exported SDK entry point.
 */
class BUILD_ENGINE_API BuildGameModule final
{
public:
    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildGameModule() = default;
    /**
     * @brief Releases the resources owned by this object.
     */
    ~BuildGameModule();

    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildGameModule(const BuildGameModule &) = delete;
    BuildGameModule &operator=(const BuildGameModule &) = delete;
    /**
     * @brief Creates this object and sets up its initial state.
     */
    BuildGameModule(BuildGameModule &&) = delete;
    BuildGameModule &operator=(BuildGameModule &&) = delete;

    /**
     * @brief Loads the requested data and reports whether it was successful.
     * @param path File path used by this operation.
     * @param imports Engine services supplied when the game module starts.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Load(const std::filesystem::path &path,
              const BuildEngineImports &imports,
              std::string *error = nullptr);
    /**
     * @brief Unloads the current game module and releases its resources.
     */
    void Unload() noexcept;

    /**
     * @brief Checks whether loaded is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsLoaded() const noexcept;
    /**
     * @brief Returns the current game.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    BuildGame *GetGame() noexcept;
    /**
     * @brief Returns the current game.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const BuildGame *GetGame() const noexcept;
    /**
     * @brief Returns the current name.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const char *GetName() const noexcept;
    /**
     * @brief Returns the services made available to a game module.
     * @return Reference to the current imports.
     */
    const BuildGameImports &GetImports() const noexcept;
    /**
     * @brief Returns the current version.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const char *GetVersion() const noexcept;
    /**
     * @brief Returns the current path.
     * @return Reference to the current path.
     */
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
