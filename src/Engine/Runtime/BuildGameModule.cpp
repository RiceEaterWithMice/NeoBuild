/**
 * @file BuildGameModule.cpp
 * @brief Loads the game shared library, checks its SDK entry point and creates and destroys the game object.
 */
#include "BuildGameModule.h"
#include "../Core/BuildEngineAPI.h"
#include "../View/BuildViewSystem.h"

#include <sstream>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #include <windows.h>
#else
    #include <dlfcn.h>
#endif

#if defined(_WIN32)

static void *OpenLibrary(const std::filesystem::path &path)
{
    return static_cast<void *>(LoadLibraryW(path.wstring().c_str()));
}

static void *FindSymbol(void *library, const char *name)
{
    FARPROC symbol = GetProcAddress(static_cast<HMODULE>(library), name);
#if defined(_M_IX86)
    if (!symbol && name[0] != '_')
    {
        const std::string decorated = std::string("_") + name;
        symbol = GetProcAddress(static_cast<HMODULE>(library), decorated.c_str());
    }
#endif
    return reinterpret_cast<void *>(symbol);
}

static void CloseLibrary(void *library) noexcept
{
    if (library) FreeLibrary(static_cast<HMODULE>(library));
}

static std::string LibraryError()
{
    const DWORD code = GetLastError();
    std::ostringstream message;
    message << "Windows loader error " << code;
    return message.str();
}
#else

static void *OpenLibrary(const std::filesystem::path &path)
{
    return dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
}

static void *FindSymbol(void *library, const char *name)
{
    return dlsym(library, name);
}

static void CloseLibrary(void *library) noexcept
{
    if (library) dlclose(library);
}

static std::string LibraryError()
{
    const char *error = dlerror();
    return error ? error : "Unknown dynamic-loader error";
}
#endif

BuildGameModule::~BuildGameModule()
{

    Unload();
}

bool BuildGameModule::Load(const std::filesystem::path &path,
                           const BuildEngineImports &imports,
                           std::string *error)
{
    if (IsLoaded())
    {
        if (error) *error = "A game module is already loaded";
        return false;
    }
    if (imports.version != BuildEngineApiVersion || !imports.engine || !imports.world)
    {
        if (error) *error = "The engine import table is invalid";
        return false;
    }

    library_ = OpenLibrary(path);
    if (!library_)
    {
        if (error) *error = "Unable to load game module '" + path.string() + "': " + LibraryError();
        return false;
    }

    auto entryPoint = reinterpret_cast<BuildGameEntryPoint>(FindSymbol(library_, "BuildGame_GetAPI"));
    if (!entryPoint)
    {
        if (error) *error = "Game module does not export BuildGame_GetAPI";

        Unload();
        return false;
    }

    exports_ = entryPoint(BuildGameApiVersion);
    if (!exports_)
    {
        if (error) *error = "Game module rejected the engine API version";

        Unload();
        return false;
    }
    if (exports_->apiVersion != BuildGameApiVersion ||

        exports_->structSize < sizeof(BuildGameExports) ||
        !exports_->CreateGame || !exports_->DestroyGame)
    {
        if (error) *error = "Game module returned an incompatible or incomplete export table";

        Unload();
        return false;
    }

    name_ = exports_->name ? exports_->name : path.stem().string();
    version_ = exports_->version ? exports_->version : "unknown";
    path_ = path;
    gameImports_.version = BuildGameApiVersion;
    gameImports_.world = imports.world;
    gameImports_.fileSystem = imports.fileSystem;
    gameImports_.compression = imports.compression;
    gameImports_.assets = imports.assets;
    gameImports_.art = imports.art;
    gameImports_.maps = imports.maps;
    gameImports_.palette = imports.palette;
    gameImports_.geometry = imports.geometry;
    gameImports_.portalVisibility = imports.portalVisibility;
    gameImports_.sprites = imports.sprites;
    gameImports_.mirrors = imports.mirrors;
    gameImports_.voxels = imports.voxels;
    gameImports_.view = imports.view;
    gameImports_.cache = imports.cache;
    gameImports_.timer = imports.timer;
    gameImports_.input = imports.input;
    gameImports_.audio = imports.audio;
    gameImports_.network = imports.network;
    gameImports_.console = imports.console;
    gameImports_.demos = imports.demos;
    gameImports_.animations = imports.animations;

    game_ = exports_->CreateGame();
    if (!game_)
    {
        if (error) *error = "Game module failed to create its game object";

        Unload();
        return false;
    }

    if (!game_->Initialize(gameImports_))
    {
        if (error) *error = "Game module initialization failed: " + name_;

        game_->Shutdown();

        exports_->DestroyGame(game_);
        game_ = nullptr;

        Unload();
        return false;
    }

    gameInitialized_ = true;
    return true;
}

void BuildGameModule::Unload() noexcept
{
    if (game_)
    {
        if (gameInitialized_) game_->Shutdown();
        gameInitialized_ = false;
        if (exports_ && exports_->DestroyGame)

            exports_->DestroyGame(game_);
        else
            delete game_;
        game_ = nullptr;
    }

    exports_ = nullptr;
    if (library_)
    {

        CloseLibrary(library_);
        library_ = nullptr;
    }


    path_.clear();

    name_.clear();

    version_.clear();
    gameImports_ = {};
}

bool BuildGameModule::IsLoaded() const noexcept { return library_ != nullptr && game_ != nullptr; }

BuildGame *BuildGameModule::GetGame() noexcept { return game_; }

const BuildGame *BuildGameModule::GetGame() const noexcept { return game_; }

const char *BuildGameModule::GetName() const noexcept { return name_.empty() ? nullptr : name_.c_str(); }

const char *BuildGameModule::GetVersion() const noexcept { return version_.empty() ? nullptr : version_.c_str(); }

const BuildGameImports &BuildGameModule::GetImports() const noexcept { return gameImports_; }

const std::filesystem::path &BuildGameModule::GetPath() const noexcept { return path_; }
