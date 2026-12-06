#include "Duke3DPlutoRuntime.h"

#include "Duke3DConCompiler.h"
#include "Duke3DPlayerController.h"
#include "Duke3DWorldInteraction.h"

#include <Resources/BuildFileSystem.h>

#include <lua.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iostream>
#include <limits>
#include <utility>
#include <vector>

namespace
{
constexpr std::size_t MaximumVariables = 64;
constexpr std::size_t MaximumVariableName = 32;
constexpr std::size_t MaximumMessageLength = 160;

bool IsVariableName(const std::string &name)
{
    if (name.empty() || name.size() > MaximumVariableName) return false;
    return std::all_of(name.begin(), name.end(), [](unsigned char character)
    {
        return std::isalnum(character) || character == '_';
    });
}

bool ReadGeneratedFile(const BuildFileSystem &fileSystem, const std::string &path,
                       std::string &contents)
{
    std::vector<std::uint8_t> bytes;
    if (!fileSystem.ReadFile(path, bytes) &&
        !fileSystem.ReadGroupEntry(path, bytes))
        return false;
    contents.assign(bytes.begin(), bytes.end());
    return true;
}

std::string GetLuaError(lua_State *state)
{
    const char *message = lua_tostring(state, -1);
    return message ? message : "unknown Pluto error";
}
}

bool Duke3DPlutoRuntime::Initialize(const BuildGameImports &imports,
                                    Duke3DPlayerController &player,
                                    Duke3DWorldInteraction &interactions,
                                    std::string *error)
{
    Shutdown();
    if (!imports.fileSystem)
    {
        if (error) *error = "game file service is not available";
        return false;
    }

    Duke3DConCompiler compiler;
    if (!compiler.Convert(imports, error)) return false;

    imports_ = &imports;
    player_ = &player;
    interactions_ = &interactions;
    state_ = luaL_newstate();
    if (!state_)
    {
        if (error) *error = "Pluto could not create a scripting state";
        Shutdown();
        return false;
    }

    // Game code gets language features, not unrestricted file, process or
    // dynamic-library access. Engine services are exposed through the 'duke' table.
    constexpr int EnabledLibraries =
        LUA_GLIBK | LUA_COLIBK | LUA_MATHLIBK | LUA_STRLIBK |
        LUA_TABLIBK | LUA_UTF8LIBK;
    luaL_openselectedlibs(state_, EnabledLibraries, 0);
    static constexpr const char *RestrictedFileFunctions[] = { "dofile", "loadfile" };
    for (const char *functionName : RestrictedFileFunctions)
    {
        lua_pushnil(state_);
        lua_setglobal(state_, functionName);
    }

    static constexpr char Bootstrap[] =
        "CON = { files = {}, sources = {}, variables = {}, defines = {}, events = {} }\n"
        "function CON.register_file(file)\n"
        "    table.insert(CON.files, file)\n"
        "    for _, line in ipairs(file.lines or {}) do\n"
        "        local tokens = line.tokens or {}\n"
        "        if tokens[1] == 'define' and tokens[2] ~= nil and tokens[3] ~= nil then\n"
        "            local number = tonumber(tokens[3])\n"
        "            CON.defines[tokens[2]] = number or tokens[3]\n"
        "        end\n"
        "    end\n"
        "end\n";
    if (luaL_loadbuffer(state_, Bootstrap, sizeof(Bootstrap) - 1,
                        "NeoBuild Pluto bootstrap") != LUA_OK ||
        lua_pcall(state_, 0, 0, 0) != LUA_OK)
    {
        if (error) *error = "could not initialize Pluto: " + GetLuaError(state_);
        Shutdown();
        return false;
    }

    lua_newtable(state_);
    lua_pushlightuserdata(state_, this);
    lua_pushcclosure(state_, &Duke3DPlutoRuntime::LuaMessage, 1);
    lua_setfield(state_, -2, "message");
    lua_pushlightuserdata(state_, this);
    lua_pushcclosure(state_, &Duke3DPlutoRuntime::LuaActivate, 1);
    lua_setfield(state_, -2, "activate");
    lua_setglobal(state_, "duke");

    if (!LoadGeneratedFiles(error))
    {
        Shutdown();
        return false;
    }

    if (error) error->clear();
    return true;
}

void Duke3DPlutoRuntime::Shutdown() noexcept
{
    if (state_)
    {
        lua_close(state_);
        state_ = nullptr;
    }
    imports_ = nullptr;
    player_ = nullptr;
    interactions_ = nullptr;
    variables_.clear();
    message_.clear();
    messageSerial_ = 0;
}

bool Duke3DPlutoRuntime::LoadGeneratedFiles(std::string *error)
{
    if (!imports_ || !imports_->fileSystem || !state_)
    {
        if (error) *error = "Pluto runtime is not initialized";
        return false;
    }

    if (!ExecuteFile(Duke3DConCompiler::ManifestPath, error)) return false;

    lua_getglobal(state_, "CON");
    lua_getfield(state_, -1, "sources");
    if (!lua_istable(state_, -1))
    {
        lua_pop(state_, 2);
        if (error) *error = "generated CON manifest does not contain a source list";
        return false;
    }

    const std::size_t count = lua_rawlen(state_, -1);
    for (std::size_t index = 1; index <= count; ++index)
    {
        lua_geti(state_, -1, static_cast<lua_Integer>(index));
        const char *pathValue = lua_tostring(state_, -1);
        const std::string path = pathValue ? pathValue : "";
        lua_pop(state_, 1);
        if (path.empty() || !ExecuteFile(path, error))
        {
            lua_pop(state_, 2);
            if (path.empty() && error)
                *error = "generated CON manifest contains an empty path";
            return false;
        }
    }

    lua_pop(state_, 2);
    return true;
}

bool Duke3DPlutoRuntime::ExecuteFile(const std::string &path, std::string *error)
{
    if (!imports_ || !imports_->fileSystem || !state_) return false;

    std::string source;
    if (!ReadGeneratedFile(*imports_->fileSystem, path, source))
    {
        if (error) *error = "generated Pluto file '" + path + "' could not be read";
        return false;
    }
    if (luaL_loadbuffer(state_, source.data(), source.size(), path.c_str()) != LUA_OK ||
        lua_pcall(state_, 0, 0, 0) != LUA_OK)
    {
        if (error) *error = path + ": " + GetLuaError(state_);
        return false;
    }
    return true;
}

bool Duke3DPlutoRuntime::CallEvent(const char *name, int argumentCount, bool *result)
{
    if (result) *result = false;
    if (!state_ || !name) return false;

    lua_getglobal(state_, "CON");
    lua_getfield(state_, -1, "events");
    lua_getfield(state_, -1, name);
    if (!lua_isfunction(state_, -1))
    {
        lua_pop(state_, 3 + argumentCount);
        return true;
    }

    lua_remove(state_, -2);
    lua_remove(state_, -2);
    lua_insert(state_, lua_gettop(state_) - argumentCount);
    if (lua_pcall(state_, argumentCount, result ? 1 : 0, 0) != LUA_OK)
    {
        std::cerr << "Duke3D Pluto event '" << name << "': "
                  << GetLuaError(state_) << '\n';
        lua_pop(state_, 1);
        return false;
    }
    if (result)
    {
        *result = lua_toboolean(state_, -1) != 0;
        lua_pop(state_, 1);
    }
    return true;
}

void Duke3DPlutoRuntime::TriggerMapStart()
{
    CallEvent("map_start", 0);
}

bool Duke3DPlutoRuntime::TriggerUse(std::int16_t lotag, std::int16_t hitag)
{
    if (!state_) return false;
    lua_pushinteger(state_, lotag);
    lua_pushinteger(state_, hitag);
    bool handled = false;
    CallEvent("use", 2, &handled);
    return handled;
}

void Duke3DPlutoRuntime::TriggerActorKilled()
{
    CallEvent("actor_killed", 0);
}

void Duke3DPlutoRuntime::TriggerPickupCollected()
{
    CallEvent("pickup_collected", 0);
}

void Duke3DPlutoRuntime::FixedUpdate(double deltaSeconds)
{
    if (!state_ || !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0) return;
    lua_pushnumber(state_, deltaSeconds);
    CallEvent("tick", 1);
}

const std::string &Duke3DPlutoRuntime::GetMessage() const noexcept
{
    return message_;
}

void Duke3DPlutoRuntime::SetMessage(std::string message)
{
    if (message.size() > MaximumMessageLength)
        message.resize(MaximumMessageLength);
    message_ = std::move(message);
    ++messageSerial_;
}

const std::map<std::string, std::int32_t> &
Duke3DPlutoRuntime::GetVariables() const noexcept
{
    RefreshVariables();
    return variables_;
}

void Duke3DPlutoRuntime::RefreshVariables() const
{
    if (!state_) return;
    variables_.clear();

    lua_getglobal(state_, "CON");
    lua_getfield(state_, -1, "variables");
    if (lua_istable(state_, -1))
    {
        lua_pushnil(state_);
        while (lua_next(state_, -2) != 0)
        {
            const char *nameValue = lua_tostring(state_, -2);
            if (nameValue && lua_isinteger(state_, -1))
            {
                const std::string name(nameValue);
                const lua_Integer value = lua_tointeger(state_, -1);
                if (IsVariableName(name) &&
                    value >= std::numeric_limits<std::int32_t>::min() &&
                    value <= std::numeric_limits<std::int32_t>::max() &&
                    variables_.size() < MaximumVariables)
                    variables_[name] = static_cast<std::int32_t>(value);
            }
            lua_pop(state_, 1);
        }
    }
    lua_pop(state_, 2);
}

bool Duke3DPlutoRuntime::RestoreVariables(
    const std::map<std::string, std::int32_t> &variables)
{
    if (variables.size() > MaximumVariables) return false;
    for (const auto &entry : variables)
        if (!IsVariableName(entry.first)) return false;

    variables_ = variables;
    if (!state_) return true;

    lua_getglobal(state_, "CON");
    if (!lua_istable(state_, -1))
    {
        lua_pop(state_, 1);
        return false;
    }
    lua_newtable(state_);
    for (const auto &entry : variables)
    {
        lua_pushinteger(state_, entry.second);
        lua_setfield(state_, -2, entry.first.c_str());
    }
    lua_setfield(state_, -2, "variables");
    lua_pop(state_, 1);
    return true;
}

bool Duke3DPlutoRuntime::GetConFileText(const std::string &fileName,
                                             std::string &source) const
{
    source.clear();
    if (!state_ || fileName.empty()) return false;

    std::string wanted = fileName;
    std::transform(wanted.begin(), wanted.end(), wanted.begin(),
        [](unsigned char character)
        {
            return static_cast<char>(std::toupper(character));
        });

    lua_getglobal(state_, "CON");
    lua_getfield(state_, -1, "files");
    if (!lua_istable(state_, -1))
    {
        lua_pop(state_, 2);
        return false;
    }

    const std::size_t fileCount = lua_rawlen(state_, -1);
    bool foundFile = false;
    for (std::size_t fileIndex = 1; fileIndex <= fileCount; ++fileIndex)
    {
        lua_geti(state_, -1, static_cast<lua_Integer>(fileIndex));
        lua_getfield(state_, -1, "name");
        const char *nameValue = lua_tostring(state_, -1);
        std::string actualName = nameValue ? nameValue : "";
        std::transform(actualName.begin(), actualName.end(), actualName.begin(),
            [](unsigned char character)
            {
                return static_cast<char>(std::toupper(character));
            });
        lua_pop(state_, 1);

        if (actualName != wanted)
        {
            lua_pop(state_, 1);
            continue;
        }

        lua_getfield(state_, -1, "lines");
        if (!lua_istable(state_, -1))
        {
            lua_pop(state_, 2);
            break;
        }

        const std::size_t lineCount = lua_rawlen(state_, -1);
        for (std::size_t lineIndex = 1; lineIndex <= lineCount; ++lineIndex)
        {
            lua_geti(state_, -1, static_cast<lua_Integer>(lineIndex));
            lua_getfield(state_, -1, "tokens");
            if (lua_istable(state_, -1))
            {
                const std::size_t tokenCount = lua_rawlen(state_, -1);
                for (std::size_t tokenIndex = 1; tokenIndex <= tokenCount; ++tokenIndex)
                {
                    lua_geti(state_, -1, static_cast<lua_Integer>(tokenIndex));
                    std::size_t length = 0;
                    const char *token = lua_tolstring(state_, -1, &length);
                    if (token)
                    {
                        if (tokenIndex > 1) source.push_back(' ');
                        source.append(token, length);
                    }
                    lua_pop(state_, 1);
                }
                source.push_back('\n');
            }
            lua_pop(state_, 2);
        }
        lua_pop(state_, 2);
        foundFile = true;
        break;
    }

    lua_pop(state_, 2);
    return foundFile;
}

int Duke3DPlutoRuntime::LuaMessage(lua_State *state)
{
    auto *runtime = static_cast<Duke3DPlutoRuntime *>(
        lua_touserdata(state, lua_upvalueindex(1)));
    if (!runtime) return 0;
    const char *message = lua_tostring(state, 1);
    runtime->SetMessage(message ? message : "");
    return 0;
}

int Duke3DPlutoRuntime::LuaActivate(lua_State *state)
{
    auto *runtime = static_cast<Duke3DPlutoRuntime *>(
        lua_touserdata(state, lua_upvalueindex(1)));
    if (!runtime || !runtime->interactions_ ||
        !lua_isinteger(state, 1) || !lua_isinteger(state, 2))
    {
        lua_pushboolean(state, false);
        return 1;
    }

    const lua_Integer lotag = lua_tointeger(state, 1);
    const lua_Integer hitag = lua_tointeger(state, 2);
    if (lotag < INT16_MIN || lotag > INT16_MAX ||
        hitag < INT16_MIN || hitag > INT16_MAX)
    {
        lua_pushboolean(state, false);
        return 1;
    }

    lua_pushboolean(state, runtime->interactions_->ActivateByTag(
        static_cast<std::int16_t>(lotag), static_cast<std::int16_t>(hitag)));
    return 1;
}
