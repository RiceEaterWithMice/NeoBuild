#include "Duke3DPlutoRuntime.h"

#include "Duke3DConCompiler.h"
#include "Duke3DPlayerController.h"
#include "Duke3DWorldInteraction.h"
#include "Duke3DActorSystem.h"
#include "Duke3DWeaponSystem.h"
#include "Duke3DSoundBank.h"
#include "../Duke3DPlayerState.h"
#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>
#include <Geometry/BuildSpriteSystem.h>

#include <Resources/BuildFileSystem.h>

#include <lua.hpp>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <iostream>
#include <iterator>
#include <limits>
#include <cstdint>
#include <random>
#include <string_view>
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

double LuaNumber(lua_State *state, int index, double fallback = 0.0)
{
    if (!lua_isnumber(state, index)) return fallback;
    return static_cast<double>(lua_tonumber(state, index));
}

std::string LuaText(lua_State *state, int index)
{
    std::size_t length = 0;
    const char *value = lua_tolstring(state, index, &length);
    return value ? std::string(value, length) : std::string{};
}

double LuaFieldNumber(lua_State *state, int table, const char *field,
                      double fallback = 0.0)
{
    const int absolute = lua_absindex(state, table);
    lua_getfield(state, absolute, field);
    const double result = LuaNumber(state, -1, fallback);
    lua_pop(state, 1);
    return result;
}

std::string LuaFieldText(lua_State *state, int table, const char *field)
{
    const int absolute = lua_absindex(state, table);
    lua_getfield(state, absolute, field);
    std::string result = LuaText(state, -1);
    lua_pop(state, 1);
    return result;
}

double LuaArrayNumber(lua_State *state, int table, std::size_t index,
                      double fallback = 0.0)
{
    const int absolute = lua_absindex(state, table);
    lua_geti(state, absolute, static_cast<lua_Integer>(index + 1));
    const double result = LuaNumber(state, -1, fallback);
    lua_pop(state, 1);
    return result;
}

std::string LuaArrayText(lua_State *state, int table, std::size_t index)
{
    const int absolute = lua_absindex(state, table);
    lua_geti(state, absolute, static_cast<lua_Integer>(index + 1));
    std::string result = LuaText(state, -1);
    lua_pop(state, 1);
    return result;
}

void SetLuaNumber(lua_State *state, int table, const char *field, double value)
{
    const int absolute = lua_absindex(state, table);
    lua_pushnumber(state, value);
    lua_setfield(state, absolute, field);
}

void SetLuaText(lua_State *state, int table, const char *field,
                const std::string &value)
{
    const int absolute = lua_absindex(state, table);
    lua_pushlstring(state, value.data(), value.size());
    lua_setfield(state, absolute, field);
}

void SetLuaBoolean(lua_State *state, int table, const char *field, bool value)
{
    const int absolute = lua_absindex(state, table);
    lua_pushboolean(state, value);
    lua_setfield(state, absolute, field);
}

void PushSpriteContext(lua_State *state, const BuildSprite &sprite)
{
    lua_newtable(state);
    const int table = lua_absindex(state, -1);
    SetLuaNumber(state, table, "x", sprite.position.x);
    SetLuaNumber(state, table, "y", sprite.position.y);
    SetLuaNumber(state, table, "z", sprite.position.z);
    SetLuaNumber(state, table, "sector", sprite.sector);
    SetLuaNumber(state, table, "status", sprite.status);
    SetLuaNumber(state, table, "texture", sprite.texture);
    SetLuaNumber(state, table, "flags", sprite.flags);
    SetLuaNumber(state, table, "palette", sprite.palette);
    SetLuaNumber(state, table, "shade", sprite.shade);
    SetLuaNumber(state, table, "clipdist", sprite.clipDistance);
    SetLuaNumber(state, table, "xrepeat", sprite.xRepeat);
    SetLuaNumber(state, table, "yrepeat", sprite.yRepeat);
    SetLuaNumber(state, table, "xoffset", sprite.xOffset);
    SetLuaNumber(state, table, "yoffset", sprite.yOffset);
    SetLuaNumber(state, table, "angle", sprite.angle);
    SetLuaNumber(state, table, "owner", sprite.owner);
    SetLuaNumber(state, table, "xvel", sprite.xVelocity);
    SetLuaNumber(state, table, "yvel", sprite.yVelocity);
    SetLuaNumber(state, table, "zvel", sprite.zVelocity);
    SetLuaNumber(state, table, "lotag", sprite.lotag);
    SetLuaNumber(state, table, "hitag", sprite.hitag);
    SetLuaNumber(state, table, "extra", sprite.extra);
}

void ReadSpriteContext(lua_State *state, int table, BuildSprite &sprite)
{
    const int absolute = lua_absindex(state, table);
    sprite.position.x = LuaFieldNumber(state, absolute, "x", sprite.position.x);
    sprite.position.y = LuaFieldNumber(state, absolute, "y", sprite.position.y);
    sprite.position.z = LuaFieldNumber(state, absolute, "z", sprite.position.z);
    sprite.sector = static_cast<std::int16_t>(std::clamp(
        LuaFieldNumber(state, absolute, "sector", sprite.sector),
        static_cast<double>(INT16_MIN), static_cast<double>(INT16_MAX)));
    sprite.status = static_cast<std::int16_t>(std::clamp(
        LuaFieldNumber(state, absolute, "status", sprite.status),
        static_cast<double>(INT16_MIN), static_cast<double>(INT16_MAX)));
    sprite.texture = static_cast<std::int16_t>(std::clamp(
        LuaFieldNumber(state, absolute, "texture", sprite.texture),
        static_cast<double>(INT16_MIN), static_cast<double>(INT16_MAX)));
    sprite.flags = static_cast<std::uint16_t>(std::clamp(
        LuaFieldNumber(state, absolute, "flags", sprite.flags), 0.0, 65535.0));
    sprite.palette = static_cast<std::uint8_t>(std::clamp(
        LuaFieldNumber(state, absolute, "palette", sprite.palette), 0.0, 255.0));
    sprite.shade = static_cast<std::int8_t>(std::clamp(
        LuaFieldNumber(state, absolute, "shade", sprite.shade), -128.0, 127.0));
    sprite.clipDistance = static_cast<std::uint8_t>(std::clamp(
        LuaFieldNumber(state, absolute, "clipdist", sprite.clipDistance), 0.0, 255.0));
    sprite.xRepeat = static_cast<std::uint8_t>(std::clamp(
        LuaFieldNumber(state, absolute, "xrepeat", sprite.xRepeat), 0.0, 255.0));
    sprite.yRepeat = static_cast<std::uint8_t>(std::clamp(
        LuaFieldNumber(state, absolute, "yrepeat", sprite.yRepeat), 0.0, 255.0));
    sprite.xOffset = static_cast<std::int8_t>(std::clamp(
        LuaFieldNumber(state, absolute, "xoffset", sprite.xOffset), -128.0, 127.0));
    sprite.yOffset = static_cast<std::int8_t>(std::clamp(
        LuaFieldNumber(state, absolute, "yoffset", sprite.yOffset), -128.0, 127.0));
    sprite.angle = static_cast<std::int16_t>(static_cast<std::int32_t>(
        LuaFieldNumber(state, absolute, "angle", sprite.angle)) & 2047);
    sprite.owner = static_cast<std::int16_t>(std::clamp(
        LuaFieldNumber(state, absolute, "owner", sprite.owner),
        static_cast<double>(INT16_MIN), static_cast<double>(INT16_MAX)));
    sprite.xVelocity = static_cast<std::int16_t>(std::clamp(
        LuaFieldNumber(state, absolute, "xvel", sprite.xVelocity),
        static_cast<double>(INT16_MIN), static_cast<double>(INT16_MAX)));
    sprite.yVelocity = static_cast<std::int16_t>(std::clamp(
        LuaFieldNumber(state, absolute, "yvel", sprite.yVelocity),
        static_cast<double>(INT16_MIN), static_cast<double>(INT16_MAX)));
    sprite.zVelocity = static_cast<std::int16_t>(std::clamp(
        LuaFieldNumber(state, absolute, "zvel", sprite.zVelocity),
        static_cast<double>(INT16_MIN), static_cast<double>(INT16_MAX)));
    sprite.lotag = static_cast<std::int16_t>(std::clamp(
        LuaFieldNumber(state, absolute, "lotag", sprite.lotag),
        static_cast<double>(INT16_MIN), static_cast<double>(INT16_MAX)));
    sprite.hitag = static_cast<std::int16_t>(std::clamp(
        LuaFieldNumber(state, absolute, "hitag", sprite.hitag),
        static_cast<double>(INT16_MIN), static_cast<double>(INT16_MAX)));
    sprite.extra = static_cast<std::int16_t>(std::clamp(
        LuaFieldNumber(state, absolute, "extra", sprite.extra),
        static_cast<double>(INT16_MIN), static_cast<double>(INT16_MAX)));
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
        "CON = CON or {}\n"
        "CON.files = CON.files or {}\n"
        "CON.sources = CON.sources or {}\n"
        "CON.variables = CON.variables or {}\n"
        "CON.variable_flags = CON.variable_flags or {}\n"
        "CON.arrays = CON.arrays or {}\n"
        "CON.array_flags = CON.array_flags or {}\n"
        "CON.defines = CON.defines or {}\n"
        "CON.events = CON.events or {}\n"
        "CON.actors = CON.actors or {}\n"
        "CON.states = CON.states or {}\n"
        "CON.actions = CON.actions or {}\n"
        "CON.moves = CON.moves or {}\n"
        "CON.ais = CON.ais or {}\n"
        "CON.actor_state = CON.actor_state or {}\n"
        "CON.startup_values = CON.startup_values or {}\n"
        "CON.text = CON.text or {}\n"
        "CON.sounds = CON.sounds or {}\n"
        "CON.levels = CON.levels or {}\n"
        "CON.music = CON.music or {}\n"
        "local con_flags = {\n"
        "  face_player=1, geth=2, getv=4, random_angle=8,\n"
        "  face_player_slow=16, spin=32, face_player_smart=64,\n"
        "  fleeenemy=128, jumptoplayer=257, seekplayer=512,\n"
        "  furthestdir=1024, dodgebullet=4096\n"
        "}\n"
        "function CON.define(name, value)\n"
        "  CON.defines[name] = value\n"
        "  CON.defines[string.upper(tostring(name))] = value\n"
        "end\n"
        "function CON.define_variable(name, value, flags)\n"
        "  CON.variables[name] = value or 0\n"
        "  CON.variable_flags[name] = flags or 0\n"
        "end\n"
        "function CON.define_array(name, size, flags)\n"
        "  size = math.max(0, math.min(262144, math.floor(tonumber(size) or 0)))\n"
        "  local values = { __size = size }\n"
        "  for index = 1, size do values[index] = 0 end\n"
        "  CON.arrays[name] = values\n"
        "  CON.array_flags[name] = flags or 0\n"
        "end\n"
        "function CON.get_variable(ctx, name)\n"
        "  local flags = CON.variable_flags[name] or 0\n"
        "  if (flags & 2) ~= 0 and ctx and type(ctx.data) == 'table' then\n"
        "    ctx.data.variables = ctx.data.variables or {}\n"
        "    if ctx.data.variables[name] == nil then ctx.data.variables[name] = CON.variables[name] or 0 end\n"
        "    return ctx.data.variables[name]\n"
        "  end\n"
        "  return CON.variables[name] or 0\n"
        "end\n"
        "function CON.set_variable(ctx, name, value)\n"
        "  value = math.tointeger(value) or math.floor(value)\n"
        "  value = ((value + 2147483648) & 0xffffffff) - 2147483648\n"
        "  local flags = CON.variable_flags[name] or 0\n"
        "  if (flags & 2) ~= 0 and ctx and type(ctx.data) == 'table' then\n"
        "    ctx.data.variables = ctx.data.variables or {}\n"
        "    ctx.data.variables[name] = value\n"
        "  else CON.variables[name] = value end\n"
        "end\n"
        "function CON.get_array(ctx, name)\n"
        "  local flags = CON.array_flags[name] or 0\n"
        "  if (flags & 2) ~= 0 and ctx and type(ctx.data) == 'table' then\n"
        "    ctx.data.arrays = ctx.data.arrays or {}\n"
        "    if ctx.data.arrays[name] == nil then\n"
        "      local source = CON.arrays[name] or {}\n"
        "      local values = { __size = source.__size or #source }\n"
        "      for index = 1, values.__size do values[index] = source[index] or 0 end\n"
        "      ctx.data.arrays[name] = values\n"
        "    end\n"
        "    return ctx.data.arrays[name]\n"
        "  end\n"
        "  return CON.arrays[name]\n"
        "end\n"
        "function CON.array_set(ctx, name, index, value)\n"
        "  local values = CON.get_array(ctx, name)\n"
        "  if not values then return false end\n"
        "  index = math.floor(tonumber(index) or -1)\n"
        "  if index < 0 or index >= (values.__size or #values) then return false end\n"
        "  local flags = CON.array_flags[name] or 0\n"
        "  value = math.tointeger(value) or math.floor(value)\n"
        "  if (flags & 1048576) ~= 0 then value = value ~= 0 and 1 or 0\n"
        "  elseif (flags & 32768) ~= 0 then value = ((value + 128) & 255) - 128\n"
        "  elseif (flags & 16384) ~= 0 then value = ((value + 32768) & 65535) - 32768 end\n"
        "  values[index + 1] = value\n"
        "  return true\n"
        "end\n"
        "function CON.array_get(ctx, name, index)\n"
        "  local values = CON.get_array(ctx, name)\n"
        "  index = math.floor(tonumber(index) or -1)\n"
        "  if not values or index < 0 or index >= (values.__size or #values) then return 0 end\n"
        "  return values[index + 1] or 0\n"
        "end\n"
        "function CON.array_resize(ctx, name, size)\n"
        "  local values = CON.get_array(ctx, name)\n"
        "  if not values then return false end\n"
        "  local oldSize = values.__size or #values\n"
        "  size = math.max(0, math.min(262144, math.floor(tonumber(size) or 0)))\n"
        "  for index = size + 1, oldSize do values[index] = nil end\n"
        "  for index = oldSize + 1, size do values[index] = 0 end\n"
        "  values.__size = size\n"
        "  return true\n"
        "end\n"
        "function CON.value(value, ctx)\n"
        "  if type(value) == 'number' then return value end\n"
        "  local key = tostring(value)\n"
        "  local defined = CON.defines[key] or CON.defines[string.upper(key)]\n"
        "  if defined ~= nil then return defined end\n"
        "  if CON.variable_flags[key] ~= nil then return CON.get_variable(ctx, key) end\n"
        "  local direct = tonumber(key)\n"
        "  if direct ~= nil then return direct end\n"
        "  local tokens = {}\n"
        "  local position = 1\n"
        "  while position <= #key do\n"
        "    local character = key:sub(position, position)\n"
        "    local pair = key:sub(position, position + 1)\n"
        "    if character:match('%s') then position = position + 1\n"
        "    elseif pair == '<<' or pair == '>>' or pair == '<=' or pair == '>=' or pair == '==' or pair == '!=' or pair == '&&' or pair == '||' then\n"
        "      tokens[#tokens + 1] = pair; position = position + 2\n"
        "    elseif character:match('[%d%.]') then\n"
        "      local first = position\n"
        "      while position <= #key and key:sub(position, position):match('[%d%.]') do position = position + 1 end\n"
        "      local number = tonumber(key:sub(first, position - 1))\n"
        "      if number == nil then return key end\n"
        "      tokens[#tokens + 1] = number\n"
        "    elseif character:match('[%a_]') then\n"
        "      local first = position\n"
        "      while position <= #key and key:sub(position, position):match('[%w_]') do position = position + 1 end\n"
        "      tokens[#tokens + 1] = key:sub(first, position - 1)\n"
        "    elseif character == '(' or character == ')' or character == '[' or character == ']' or character == '+' or character == '-' or character == '*' or character == '/' or character == '%' or character == '&' or character == '|' or character == '^' or character == '~' or character == '<' or character == '>' or character == '!' then\n"
        "      tokens[#tokens + 1] = character; position = position + 1\n"
        "    else return key end\n"
        "  end\n"
        "  local precedence = { ['||']=1, ['|']=2, ['^']=3, ['&&']=4, ['&']=5, ['==']=6, ['!=']=6, ['<']=7, ['>']=7, ['<=']=7, ['>=']=7, ['<<']=8, ['>>']=8, ['+']=9, ['-']=9, ['*']=10, ['/']=10, ['%']=10 }\n"
        "  local cursor = 1\n"
        "  local parseExpression\n"
        "  local function primary()\n"
        "    local token = tokens[cursor]\n"
        "    if token == nil then error('missing expression value') end\n"
        "    cursor = cursor + 1\n"
        "    if token == '+' then return primary() end\n"
        "    if token == '-' then return -primary() end\n"
        "    if token == '!' then return primary() == 0 and 1 or 0 end\n"
        "    if token == '~' then return ~math.tointeger(primary()) end\n"
        "    if token == '(' then\n"
        "      local result = parseExpression(1)\n"
        "      if tokens[cursor] ~= ')' then error('missing closing parenthesis') end\n"
        "      cursor = cursor + 1\n"
        "      return result\n"
        "    end\n"
        "    if type(token) == 'number' then return token end\n"
        "    if type(token) == 'string' then\n"
        "      if tokens[cursor] == '[' then\n"
        "        cursor = cursor + 1\n"
        "        local index = parseExpression(1)\n"
        "        if tokens[cursor] ~= ']' then error('missing array bracket') end\n"
        "        cursor = cursor + 1\n"
        "        return CON.array_get(ctx, token, index)\n"
        "      end\n"
        "      local result = nil\n"
        "      if CON.variable_flags[token] ~= nil then result = CON.get_variable(ctx, token) end\n"
        "      if result == nil then result = CON.defines[token] or CON.defines[string.upper(token)] end\n"
        "      local number = tonumber(result)\n"
        "      if number == nil then error('unknown expression name ' .. token) end\n"
        "      return number\n"
        "    end\n"
        "    error('invalid expression token')\n"
        "  end\n"
        "  parseExpression = function(minimum)\n"
        "    local left = primary()\n"
        "    while true do\n"
        "      local operator = tokens[cursor]\n"
        "      local level = precedence[operator]\n"
        "      if level == nil or level < minimum then break end\n"
        "      cursor = cursor + 1\n"
        "      local right = parseExpression(level + 1)\n"
        "      if operator == '+' then left = left + right\n"
        "      elseif operator == '-' then left = left - right\n"
        "      elseif operator == '*' then left = left * right\n"
        "      elseif operator == '/' then if right == 0 then error('division by zero') end; left = math.modf(left / right)\n"
        "      elseif operator == '%' then if right == 0 then error('modulo by zero') end; left = left % right\n"
        "      elseif operator == '|' then left = math.tointeger(left) | math.tointeger(right)\n"
        "      elseif operator == '&' then left = math.tointeger(left) & math.tointeger(right)\n"
        "      elseif operator == '^' then left = math.tointeger(left) ~ math.tointeger(right)\n"
        "      elseif operator == '<<' then left = math.tointeger(left) << math.tointeger(right)\n"
        "      elseif operator == '>>' then left = math.tointeger(left) >> math.tointeger(right)\n"
        "      elseif operator == '==' then left = left == right and 1 or 0\n"
        "      elseif operator == '!=' then left = left ~= right and 1 or 0\n"
        "      elseif operator == '<' then left = left < right and 1 or 0\n"
        "      elseif operator == '>' then left = left > right and 1 or 0\n"
        "      elseif operator == '<=' then left = left <= right and 1 or 0\n"
        "      elseif operator == '>=' then left = left >= right and 1 or 0\n"
        "      elseif operator == '&&' then left = (left ~= 0 and right ~= 0) and 1 or 0\n"
        "      elseif operator == '||' then left = (left ~= 0 or right ~= 0) and 1 or 0 end\n"
        "    end\n"
        "    return left\n"
        "  end\n"
        "  local ok, result = pcall(function()\n"
        "    local answer = parseExpression(1)\n"
        "    if cursor <= #tokens then error('unexpected expression token') end\n"
        "    return answer\n"
        "  end)\n"
        "  if ok then return result end\n"
        "  return key\n"
        "end\n"
        "function CON.mask(values, ctx)\n"
        "  local result = 0\n"
        "  if type(values) ~= 'table' then values = { values } end\n"
        "  for _, value in ipairs(values) do\n"
        "    local resolved = CON.value(value, ctx)\n"
        "    if type(resolved) == 'number' then result = result | (math.tointeger(resolved) or 0)\n"
        "    else result = result | (con_flags[string.lower(tostring(resolved))] or 0) end\n"
        "  end\n"
        "  return result\n"
        "end\n"
        "function CON.register_move(name, values) CON.moves[name] = values end\n"
        "function CON.register_file(file)\n"
        "  table.insert(CON.files, file)\n"
        "  for _, line in ipairs(file.lines or {}) do\n"
        "    local tokens = line.tokens or {}\n"
        "    if string.lower(tokens[1] or '') == 'define' and tokens[2] and tokens[3] then\n"
        "      local expression = table.concat(tokens, ' ', 3)\n"
        "      local value = CON.value(expression)\n"
        "      CON.defines[tokens[2]] = value\n"
        "      CON.defines[string.upper(tokens[2])] = value\n"
        "    end\n"
        "  end\n"
        "end\n"
        "function CON.actor_type(value)\n"
        "  if type(value) == 'number' then return math.tointeger(value) or 0 end\n"
        "  local name = string.lower(tostring(value))\n"
        "  local types = { notenemy=0, enemy=1, enemystayput=2, stayput=2, rotfixed=4 }\n"
        "  if types[name] ~= nil then return types[name] end\n"
        "  return math.tointeger(CON.value(value)) or 0\n"
        "end\n"
        "function CON.register_actor(tile, actor_type, strength, action, move, flags, run)\n"
        "  tile = CON.value(tile)\n"
        "  CON.actors[tile] = { tile=tile, actor_type=CON.actor_type(actor_type), strength=CON.value(strength),\n"
        "    action=action, move=move, flags=flags or 0, run=run }\n"
        "end\n"
        "function CON.register_state(name, run) CON.states[name] = run end\n"
        "function CON.register_action(name, values) CON.actions[name] = values end\n"

        "function CON.register_ai(name, values)\n"
        "  local flags = {}; for index = 3, #values do flags[#flags + 1] = values[index] end\n"
        "  CON.ais[name] = { action=values[1], move=values[2], flags=CON.mask(flags) }\n"
        "end\n"
        "function CON.startup(values) CON.startup_values = values end\n"
        "function CON.text_definition(kind, index, value)\n"
        "  local bucket = CON.text[kind] or {}; CON.text[kind] = bucket; bucket[CON.value(index)] = value\n"
        "end\n"
        "function CON.set_beta_name(value) CON.beta_name = value end\n"
        "function CON.sound_definition(number, filename, settings)\n"
        "  CON.sounds[CON.value(number)] = { filename=filename, settings=settings }\n"
        "end\n"
        "function CON.level_definition(volume, level, filename, par, design, title)\n"
        "  CON.levels[tostring(CON.value(volume)) .. ':' .. tostring(CON.value(level))] = {\n"
        "    filename=filename, par=CON.value(par), design=CON.value(design), title=title }\n"
        "end\n"
        "function CON.music_definition(volume, tracks) CON.music[CON.value(volume)] = tracks end\n"
        "function CON.command(ctx, name, args) return duke.command(ctx, name, args) end\n"
        "function CON.test(ctx, name, args) return duke.condition(ctx, name, args) end\n"
        "function CON.include(path)\n"
        "  local ok, message = duke.include(path)\n"
        "  if not ok then error(message or ('could not include ' .. tostring(path))) end\n"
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
    lua_pushlightuserdata(state_, this);
    lua_pushcclosure(state_, &Duke3DPlutoRuntime::LuaCommand, 1);
    lua_setfield(state_, -2, "command");
    lua_pushlightuserdata(state_, this);
    lua_pushcclosure(state_, &Duke3DPlutoRuntime::LuaCondition, 1);
    lua_setfield(state_, -2, "condition");
    lua_pushlightuserdata(state_, this);
    lua_pushcclosure(state_, &Duke3DPlutoRuntime::LuaInclude, 1);
    lua_setfield(state_, -2, "include");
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
    actors_ = nullptr;
    weapons_ = nullptr;
    sounds_ = nullptr;
    variables_.clear();
    message_.clear();
    messageSerial_ = 0;
    activeQuoteId_ = -1;
    loadedGeneratedFiles_.clear();
    loadingGeneratedFiles_.clear();
    unsupportedCommandCount_ = 0;
    monstersOff_ = false;
    respawnMonsters_ = false;
    respawnItems_ = false;
    respawnInventory_ = false;
    scriptTicAccumulator_ = 0.0;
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
    lua_getfield(state_, -1, "roots");
    if (!lua_istable(state_, -1))
    {
        lua_pop(state_, 2);
        if (error) *error = "generated CON manifest does not contain a root file list";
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
    if (!imports_ || !imports_->fileSystem || !state_ || path.empty()) return false;

    std::string key = path;
    std::transform(key.begin(), key.end(), key.begin(),
        [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    if (loadedGeneratedFiles_.find(key) != loadedGeneratedFiles_.end()) return true;
    if (loadingGeneratedFiles_.find(key) != loadingGeneratedFiles_.end())
    {
        if (error) *error = "generated Pluto include cycle detected at '" + path + "'";
        return false;
    }

    loadingGeneratedFiles_.insert(key);
    std::string source;
    if (!ReadGeneratedFile(*imports_->fileSystem, path, source))
    {
        loadingGeneratedFiles_.erase(key);
        if (error) *error = "generated Pluto file '" + path + "' could not be read";
        return false;
    }
    if (luaL_loadbuffer(state_, source.data(), source.size(), path.c_str()) != LUA_OK ||
        lua_pcall(state_, 0, 0, 0) != LUA_OK)
    {
        if (error) *error = path + ": " + GetLuaError(state_);
        loadingGeneratedFiles_.erase(key);
        return false;
    }

    loadingGeneratedFiles_.erase(key);
    loadedGeneratedFiles_.insert(key);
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

void Duke3DPlutoRuntime::ExecuteActorScripts(double deltaSeconds)
{
    if (!state_ || !imports_ || !imports_->world || !imports_->sprites || !actors_ ||
        !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0)
        return;

    constexpr double ActorTicSeconds = 1.0 / 26.0;
    scriptTicAccumulator_ = std::min(scriptTicAccumulator_ + deltaSeconds, 0.5);
    std::size_t executedTics = 0;
    while (scriptTicAccumulator_ + 1.0e-9 >= ActorTicSeconds && executedTics < 13)
    {
        ExecuteActorScriptsTic(ActorTicSeconds);
        scriptTicAccumulator_ -= ActorTicSeconds;
        ++executedTics;
    }
}

void Duke3DPlutoRuntime::ExecuteActorScriptsTic(double deltaSeconds)
{
    if (!state_ || !imports_ || !imports_->world || !imports_->sprites || !actors_)
        return;

    BuildWorld &world = *imports_->world;
    // A sprite created by a running CON actor starts on the next actor tic.
    const std::size_t actorCountAtTicStart = world.sprites.size();
    for (std::size_t spriteIndex = 0;
         spriteIndex < actorCountAtTicStart; ++spriteIndex)
    {
        BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
        if (!sprite || sprite->sector < 0 || !actors_->IsActor(spriteIndex))
            continue;

        const int base = lua_gettop(state_);
        lua_getglobal(state_, "CON");
        const int conTable = lua_absindex(state_, -1);
        lua_getfield(state_, conTable, "actors");
        const int actorTable = lua_absindex(state_, -1);
        lua_pushinteger(state_, sprite->texture);
        lua_gettable(state_, actorTable);
        if (!lua_istable(state_, -1))
        {
            lua_settop(state_, base);
            continue;
        }
        const int actorDefinition = lua_absindex(state_, -1);
        lua_getfield(state_, actorDefinition, "run");
        if (!lua_isfunction(state_, -1))
        {
            lua_settop(state_, base);
            continue;
        }
        const int handlerReference = luaL_ref(state_, LUA_REGISTRYINDEX);

        lua_getfield(state_, conTable, "actor_state");
        const int actorStateTable = lua_absindex(state_, -1);
        lua_pushinteger(state_, static_cast<lua_Integer>(spriteIndex));
        lua_gettable(state_, actorStateTable);
        if (!lua_istable(state_, -1))
        {
            lua_pop(state_, 1);
            lua_newtable(state_);
            lua_pushinteger(state_, static_cast<lua_Integer>(spriteIndex));
            lua_pushvalue(state_, -2);
            lua_settable(state_, actorStateTable);
        }
        const int actorData = lua_absindex(state_, -1);
        if (LuaFieldNumber(state_, actorData, "initialized") == 0.0)
        {
            SetLuaNumber(state_, actorData, "initialized", 1.0);
            const std::int32_t actorType = static_cast<std::int32_t>(
                LuaFieldNumber(state_, actorDefinition, "actor_type"));
            SetLuaNumber(state_, actorData, "home_sector",
                         (actorType & 2) != 0 ? sprite->sector : -1.0);
            SetLuaNumber(state_, actorData, "actor_type", actorType);
            SetLuaNumber(state_, actorData, "count", 0.0);
            SetLuaNumber(state_, actorData, "action_tic", 0.0);
            SetLuaNumber(state_, actorData, "action_count", 0.0);
            SetLuaNumber(state_, actorData, "action_frame", 0.0);
            const std::string initialAction = LuaFieldText(state_, actorDefinition, "action");
            const std::string initialMove = LuaFieldText(state_, actorDefinition, "move");
            if (!initialAction.empty())
            {
                SetLuaText(state_, actorData, "action", initialAction);
                SetLuaNumber(state_, actorData, "action_base_tile", sprite->texture);
            }
            if (!initialMove.empty())
                SetLuaText(state_, actorData, "move", initialMove);
            SetLuaNumber(state_, actorData, "move_flags", sprite->hitag);
        }

        const double sleepRemaining = LuaFieldNumber(state_, actorData, "sleep_time");
        if (sleepRemaining > 0.0)
        {
            SetLuaNumber(state_, actorData, "sleep_time",
                         std::max(0.0, sleepRemaining - 1.0));
        } else
        {
            lua_newtable(state_);
            const int context = lua_absindex(state_, -1);
            SetLuaNumber(state_, context, "index", static_cast<double>(spriteIndex));
            SetLuaNumber(state_, context, "delta", deltaSeconds);
            const std::int32_t actorHealth = actors_->GetHealth(spriteIndex);
            const double previousHealth = LuaFieldNumber(state_, actorData, "last_health",
                                                          actorHealth);
            SetLuaNumber(state_, context, "health", actorHealth);
            SetLuaNumber(state_, context, "damaged", actorHealth < previousHealth ? 1.0 : 0.0);
            SetLuaNumber(state_, actorData, "last_health", actorHealth);
            SetLuaNumber(state_, context, "actor_type",
                         LuaFieldNumber(state_, actorData, "actor_type",
                             LuaFieldNumber(state_, actorDefinition, "actor_type")));
            SetLuaNumber(state_, context, "flags",
                         LuaFieldNumber(state_, actorDefinition, "flags"));
            SetLuaNumber(state_, context, "spawned_by", sprite->owner);
            if (sprite->owner >= 0)
            {
                const BuildSprite *ownerSprite = imports_->sprites->Get(
                    static_cast<std::size_t>(sprite->owner));
                if (ownerSprite)
                    SetLuaNumber(state_, context, "spawned_by_tile", ownerSprite->texture);
            }
            lua_pushvalue(state_, actorData);
            lua_setfield(state_, context, "data");

            PushSpriteContext(state_, *sprite);
            lua_setfield(state_, context, "sprite");

            lua_newtable(state_);
            const int playerContext = lua_absindex(state_, -1);
            const BuildCamera &camera = world.camera;
            SetLuaNumber(state_, playerContext, "x", camera.position.x);
            SetLuaNumber(state_, playerContext, "y", camera.position.y);
            SetLuaNumber(state_, playerContext, "z", camera.position.z);
            SetLuaNumber(state_, playerContext, "sector", camera.sector);
            SetLuaNumber(state_, playerContext, "angle", camera.angle);
            if (player_)
            {
                SetLuaNumber(state_, playerContext, "health", player_->GetState().GetHealth());
                SetLuaNumber(state_, playerContext, "armor", player_->GetState().GetArmor());
                SetLuaNumber(state_, playerContext, "current_weapon",
                             static_cast<std::int32_t>(player_->GetState().GetCurrentWeapon()));
            }
            lua_setfield(state_, context, "player");

            const std::string action = LuaFieldText(state_, actorData, "action").empty()
                ? LuaFieldText(state_, actorDefinition, "action")
                : LuaFieldText(state_, actorData, "action");
            const std::string move = LuaFieldText(state_, actorData, "move").empty()
                ? LuaFieldText(state_, actorDefinition, "move")
                : LuaFieldText(state_, actorData, "move");
            const std::string stateName = LuaFieldText(state_, actorData, "state");
            const std::string aiName = LuaFieldText(state_, actorData, "ai");
            SetLuaText(state_, context, "action", action);
            SetLuaText(state_, context, "move", move);
            SetLuaText(state_, context, "state", stateName);
            SetLuaText(state_, context, "ai", aiName);
            SetLuaNumber(state_, context, "count", LuaFieldNumber(state_, actorData, "count"));
            SetLuaNumber(state_, context, "action_count",
                         LuaFieldNumber(state_, actorData, "action_count"));
            SetLuaNumber(state_, context, "move_speed",
                         LuaFieldNumber(state_, actorData, "move_speed"));
            SetLuaNumber(state_, context, "move_flags",
                         LuaFieldNumber(state_, actorData, "move_flags"));

            UpdateScriptAction(state_, context, spriteIndex);

            lua_rawgeti(state_, LUA_REGISTRYINDEX, handlerReference);
            lua_pushvalue(state_, context);
            if (lua_pcall(state_, 1, 0, 0) != LUA_OK)
            {
                const BuildSprite *currentSprite = imports_->sprites->Get(spriteIndex);
                std::cerr << "Duke3D Pluto actor " << spriteIndex << " (tile "
                          << (currentSprite ? currentSprite->texture : -1)
                          << "): " << GetLuaError(state_) << '\n';
                lua_pop(state_, 1);
            }

            lua_getfield(state_, context, "kill");
            const bool killRequested = lua_toboolean(state_, -1) != 0;
            lua_pop(state_, 1);
            if (killRequested)
            {
                lua_pop(state_, 1);
                luaL_unref(state_, LUA_REGISTRYINDEX, handlerReference);
                lua_settop(state_, base);
                continue;
            }

            // CON commands can append sprites and move the sprite vector.
            // Reacquire this actor by index before applying its script changes.
            BuildSprite *currentSprite = imports_->sprites->Get(spriteIndex);
            if (!currentSprite)
            {
                lua_pop(state_, 1);
                luaL_unref(state_, LUA_REGISTRYINDEX, handlerReference);
                lua_settop(state_, base);
                continue;
            }

            const std::int16_t previousSector = currentSprite->sector;
            UpdateScriptMovement(state_, context, spriteIndex, deltaSeconds);
            SetLuaNumber(state_, actorData, "count",
                         LuaFieldNumber(state_, actorData, "count") + 1.0);
            SetLuaNumber(state_, context, "count",
                         LuaFieldNumber(state_, actorData, "count"));
            lua_getfield(state_, context, "sprite");
            if (lua_istable(state_, -1))
            {
                const int spriteContext = lua_absindex(state_, -1);
                currentSprite = imports_->sprites->Get(spriteIndex);
                if (!currentSprite)
                {
                    lua_pop(state_, 2);
                    luaL_unref(state_, LUA_REGISTRYINDEX, handlerReference);
                    lua_settop(state_, base);
                    continue;
                }
                ReadSpriteContext(state_, spriteContext, *currentSprite);
                if (currentSprite->sector != previousSector)
                    imports_->sprites->SetSector(spriteIndex, currentSprite->sector);
            }
            lua_pop(state_, 1);

            lua_getfield(state_, context, "kill");
            const bool killActor = lua_toboolean(state_, -1) != 0;
            lua_pop(state_, 1);
            if (killActor)
                actors_->Kill(spriteIndex);

            lua_pop(state_, 1); // context
        }

        luaL_unref(state_, LUA_REGISTRYINDEX, handlerReference);
        lua_settop(state_, base);
    }
}

void Duke3DPlutoRuntime::UpdateScriptAction(lua_State *state, int context,
                                                std::size_t spriteIndex)
{
    if (!state || !imports_ || !imports_->sprites) return;
    BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
    if (!sprite) return;

    const int absoluteContext = lua_absindex(state, context);
    lua_getfield(state, absoluteContext, "data");
    if (!lua_istable(state, -1))
    {
        lua_pop(state, 1);
        return;
    }
    const int data = lua_absindex(state, -1);

    const std::string actionName = LuaFieldText(state, absoluteContext, "action");
    if (!actionName.empty())
    {
        // Atomic advances the action counter by four 120 Hz sub-ticks per game tic.
        double actionTic = static_cast<double>(sprite->lotag) + 4.0;
        double frameOffset = LuaFieldNumber(state, data, "action_frame");
        const int originalTop = lua_gettop(state);
        lua_getglobal(state, "CON");
        lua_getfield(state, -1, "actions");
        lua_getfield(state, -1, actionName.c_str());
        if (lua_istable(state, -1))
        {
            const double startTile = LuaArrayNumber(state, -1, 0);
            const double frameCount = std::max(1.0, LuaArrayNumber(state, -1, 1, 1.0));
            const double actionType = LuaArrayNumber(state, -1, 2);
            const double frameIncrement = LuaArrayNumber(state, -1, 3, 1.0);
            const double delayTics = std::max(1.0, LuaArrayNumber(state, -1, 4, 1.0));
            if (actionTic > delayTics)
            {
                actionTic = 0.0;
                frameOffset += frameIncrement;
                SetLuaNumber(state, data, "action_count",
                             LuaFieldNumber(state, data, "action_count") + 1.0);
                if (std::abs(frameOffset) >= std::abs(frameCount * frameIncrement))
                    frameOffset = 0.0;
            }
            double baseTile = LuaFieldNumber(state, data, "action_base_tile", -1.0);
            if (baseTile < 0.0)
            {
                baseTile = sprite->texture;
                SetLuaNumber(state, data, "action_base_tile", baseTile);
            }
            sprite->texture = static_cast<std::int16_t>(std::clamp(
                baseTile + startTile + frameOffset, 0.0, static_cast<double>(INT16_MAX)));
            SetLuaNumber(state, data, "action_type", actionType);
            SetLuaNumber(state, data, "action_delay", delayTics);
        }
        sprite->lotag = static_cast<std::int16_t>(std::clamp(
            actionTic, static_cast<double>(INT16_MIN), static_cast<double>(INT16_MAX)));
        SetLuaNumber(state, data, "action_tic", actionTic);
        SetLuaNumber(state, data, "action_frame", frameOffset);
        SetLuaNumber(state, absoluteContext, "action_count",
                     LuaFieldNumber(state, data, "action_count"));
        lua_settop(state, originalTop);
    }

    lua_pop(state, 1);
}

void Duke3DPlutoRuntime::UpdateScriptMovement(lua_State *state, int context,
                                               std::size_t spriteIndex,
                                               double deltaSeconds)
{
    if (!imports_ || !imports_->world || !imports_->sprites || !imports_->geometry)
        return;
    BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
    if (!sprite) return;

    const int absoluteContext = lua_absindex(state, context);
    lua_getfield(state, absoluteContext, "sprite");
    if (lua_istable(state, -1))
        ReadSpriteContext(state, -1, *sprite);
    lua_pop(state, 1);

    const int previousSector = sprite->sector;
    lua_getfield(state, absoluteContext, "data");
    const int data = lua_absindex(state, -1);
    double speed = LuaFieldNumber(state, absoluteContext, "move_speed",
                                  LuaFieldNumber(state, data, "move_speed"));
    std::uint32_t flags = static_cast<std::uint32_t>(std::max(0.0,
        LuaFieldNumber(state, absoluteContext, "move_flags",
                       LuaFieldNumber(state, data, "move_flags"))));
    flags |= static_cast<std::uint32_t>(std::max(0.0,
        LuaFieldNumber(state, absoluteContext, "flags")));
    if (speed <= 0.0)
    {
        const std::string moveName = LuaFieldText(state, absoluteContext, "move");
        if (!moveName.empty())
        {
            lua_getglobal(state, "CON");
            lua_getfield(state, -1, "moves");
            lua_getfield(state, -1, moveName.c_str());
            if (lua_istable(state, -1))
            {
                const double declaredSpeed = LuaArrayNumber(state, -1, 0);
                const double declaredVertical = LuaArrayNumber(state, -1, 1);
                lua_pop(state, 3);
                SetLuaNumber(state, data, "move_velocity", declaredSpeed);
                SetLuaNumber(state, data, "move_vertical_velocity", declaredVertical);
                speed = declaredSpeed;
            } else
            {
                lua_pop(state, 3);
            }
        }
    }

    const BuildCamera &playerCamera = imports_->world->camera;
    const double dx = playerCamera.position.x - sprite->position.x;
    const double dy = playerCamera.position.y - sprite->position.y;
    const double distance = std::sqrt(dx * dx + dy * dy);
    const std::int32_t playerAngle = imports_->geometry->GetAngle(
        static_cast<std::int32_t>(std::clamp(dx, -2147483647.0, 2147483647.0)),
        static_cast<std::int32_t>(std::clamp(dy, -2147483647.0, 2147483647.0))) & 2047;

    BuildVector3 seekTarget = playerCamera.position;
    if ((flags & 512u) != 0 && player_)
    {
        const BuildSprite *holoDuke = player_->GetHoloDukeSprite();
        if (holoDuke && holoDuke->sector >= 0)
        {
            BuildVector3 hologramProbe = holoDuke->position;
            hologramProbe.z -= static_cast<double>(random_() & ((32u << 8) - 1u));
            if (imports_->geometry->CanSee(
                    hologramProbe, holoDuke->sector,
                    sprite->position, sprite->sector))
                seekTarget = holoDuke->position;
        }
    }
    const double seekDx = seekTarget.x - sprite->position.x;
    const double seekDy = seekTarget.y - sprite->position.y;
    const std::int32_t seekPlayerAngle = imports_->geometry->GetAngle(
        static_cast<std::int32_t>(std::clamp(
            seekDx, -2147483647.0, 2147483647.0)),
        static_cast<std::int32_t>(std::clamp(
            seekDy, -2147483647.0, 2147483647.0))) & 2047;

    const std::int32_t actorType = static_cast<std::int32_t>(
        LuaFieldNumber(state, data, "actor_type"));

    const double targetHorizontal = LuaFieldNumber(state, data, "move_velocity", speed);
    const double targetVertical = LuaFieldNumber(state, data, "move_vertical_velocity");
    const double approach = std::min(1.0, deltaSeconds * 13.0);
    if ((flags & 2u) != 0)
    {
        const double velocity = sprite->xVelocity +
            (targetHorizontal - sprite->xVelocity) * approach;
        sprite->xVelocity = static_cast<std::int16_t>(std::clamp(
            std::lround(velocity), static_cast<long>(INT16_MIN),
            static_cast<long>(INT16_MAX)));
    } else if (sprite->xVelocity == 0 && targetHorizontal != 0.0)
    {
        sprite->xVelocity = static_cast<std::int16_t>(std::clamp(
            std::lround(targetHorizontal), static_cast<long>(INT16_MIN),
            static_cast<long>(INT16_MAX)));
    }

    if ((flags & 4u) != 0)
    {
        const double targetZVelocity = targetVertical * 16.0;
        const double velocity = sprite->zVelocity +
            (targetZVelocity - sprite->zVelocity) * approach;
        sprite->zVelocity = static_cast<std::int16_t>(std::clamp(
            std::lround(velocity), static_cast<long>(INT16_MIN),
            static_cast<long>(INT16_MAX)));
    }

    const std::int32_t moveTic = static_cast<std::int32_t>(
        LuaFieldNumber(state, data, "move_tic")) + 1;
    SetLuaNumber(state, data, "move_tic", moveTic);

    std::int32_t angle = sprite->angle & 2047;
    const auto angleDifference = [](std::int32_t target, std::int32_t current)
    {
        std::int32_t difference = (target - current) & 2047;
        if (difference > 1023) difference -= 2048;
        return difference;
    };
    const auto quarterTurn = [&angleDifference](std::int32_t target,
                                                 std::int32_t current)
    {
        const std::int32_t difference = angleDifference(target, current);
        std::int32_t step = difference >= 0
            ? difference / 4 : -((-difference + 3) / 4);
        if (step > -8 && step < 0) step = 0;
        return step;
    };

    if ((actorType & 4) == 0)
    {
        if ((flags & 1u) != 0)
            angle = (angle + quarterTurn(playerAngle, angle)) & 2047;

        if ((flags & 32u) != 0)
        {
            constexpr double FullTurn = 6.28318530717958647692;
            const std::int32_t sineIndex = (moveTic << 3) & 2047;
            const double sine = std::sin(
                static_cast<double>(sineIndex) * FullTurn / 2048.0);
            angle = (angle + static_cast<std::int32_t>(std::floor(sine * 256.0))) & 2047;
        }

        if ((flags & 16u) != 0)
        {
            const std::int32_t difference = angleDifference(playerAngle, angle);
            if (difference != 0)
                angle = (angle + (difference > 0 ? 32 : -32)) & 2047;
        }

        if ((flags & 64u) != 0 && player_)
        {
            const BuildVector3 playerVelocity = player_->GetHorizontalVelocity();
            const double predictedX = playerCamera.position.x + playerVelocity.x / 768.0;
            const double predictedY = playerCamera.position.y + playerVelocity.y / 768.0;
            const std::int32_t smartAngle = imports_->geometry->GetAngle(
                static_cast<std::int32_t>(std::clamp(
                    predictedX - sprite->position.x, -2147483647.0, 2147483647.0)),
                static_cast<std::int32_t>(std::clamp(
                    predictedY - sprite->position.y, -2147483647.0, 2147483647.0))) & 2047;
            angle = (angle + quarterTurn(smartAngle, angle)) & 2047;
        }

        if ((flags & 512u) != 0)
            angle = seekPlayerAngle;
    }

    if ((flags & 257u) == 257u && moveTic < 16)
    {
        constexpr double FullTurn = 6.28318530717958647692;
        const std::int32_t sineIndex = (512 + (moveTic << 4)) & 2047;
        const double sine = std::sin(
            static_cast<double>(sineIndex) * FullTurn / 2048.0);
        const std::int32_t jumpImpulse = static_cast<std::int32_t>(
            std::floor(sine * 512.0));
        sprite->zVelocity = static_cast<std::int16_t>(std::clamp(
            static_cast<std::int32_t>(sprite->zVelocity) - jumpImpulse,
            static_cast<int>(INT16_MIN), static_cast<int>(INT16_MAX)));
    }

    if ((flags & 8u) != 0 &&
        LuaFieldNumber(state, data, "random_angle_set") == 0.0)
    {
        std::uniform_int_distribution<std::int32_t> distribution(0, 2047);
        angle = distribution(random_);
        SetLuaNumber(state, data, "random_angle_set", 1.0);
    }
    if ((flags & 4096u) != 0)
    {
        constexpr double FullTurn = 6.28318530717958647692;
        const double actorRadians = static_cast<double>(angle) * FullTurn / 2048.0;
        const double actorDirectionX = std::cos(actorRadians);
        const double actorDirectionY = std::sin(actorRadians);
        for (std::size_t index = 0; index < imports_->world->sprites.size(); ++index)
        {
            const BuildSprite &projectile = imports_->world->sprites[index];
            if (projectile.status != 4 || projectile.sector != sprite->sector ||
                projectile.owner == static_cast<std::int16_t>(spriteIndex))
                continue;

            const double offsetX = projectile.position.x - sprite->position.x;
            const double offsetY = projectile.position.y - sprite->position.y;
            if (actorDirectionX * offsetX + actorDirectionY * offsetY < 0.0)
                continue;

            const double projectileRadians =
                static_cast<double>(projectile.angle & 2047) * FullTurn / 2048.0;
            const double projectileDirectionX = std::cos(projectileRadians);
            const double projectileDirectionY = std::sin(projectileRadians);
            if (projectileDirectionX * offsetX +
                    projectileDirectionY * offsetY >= 0.0)
                continue;

            // Atomic dodges only projectiles that are travelling toward the
            // actor and pass within 256 BUILD units of its current path.
            const double cross = projectileDirectionX * offsetY -
                projectileDirectionY * offsetX;
            if (std::abs(cross) >= 256.0) continue;

            angle = (angle - (512 + static_cast<std::int32_t>(random_() & 1024u))) & 2047;
            break;
        }
    }

    if ((flags & (128u | 1024u)) != 0 && (actorType & 4) == 0 &&
        (moveTic & 31) == 0)
    {
        if ((moveTic & 63) > 2)
        {
            angle = (angle + 1024) & 2047;
        } else
        {
            constexpr double FullTurn = 6.28318530717958647692;
            const auto distanceAlong = [this, sprite, FullTurn](std::int32_t direction)
            {
                const double radians = static_cast<double>(direction & 2047) *
                    FullTurn / 2048.0;
                const BuildMoveResult result = imports_->geometry->ClipMove(
                    sprite->position, sprite->sector,
                    { std::cos(radians) * 16384.0, std::sin(radians) * 16384.0 },
                    std::max(8.0, static_cast<double>(sprite->clipDistance) * 2.0),
                    4.0 * 256.0, 4.0 * 256.0, 0x00010001u);
                return std::abs(result.position.x - sprite->position.x) +
                    std::abs(result.position.y - sprite->position.y);
            };

            const std::int32_t opposite = (angle + 1024) & 2047;
            if (distanceAlong(opposite) > distanceAlong(angle))
                angle = opposite;
        }

        if ((flags & 1024u) != 0 && player_)
            sprite->owner = static_cast<std::int16_t>(
                std::clamp(player_->GetPlayerSpriteIndex(), -1, 32767));
    }
    sprite->angle = static_cast<std::int16_t>(angle);

    if ((flags & 257u) == 257u && sprite->zVelocity >= 0)
        sprite->zVelocity = -512;

    const double horizontalSpeed = std::max(
        std::abs(static_cast<double>(sprite->xVelocity)),
        std::abs(targetHorizontal));
    if (horizontalSpeed > 0.0 && distance > 1.0)
    {
        constexpr double TwoPi = 6.28318530717958647692;
        const double radians = static_cast<double>(sprite->angle) * TwoPi / 2048.0;
        const double movement = std::clamp(horizontalSpeed * deltaSeconds, 0.0, 2048.0);
        const BuildMoveResult moved = imports_->geometry->ClipMove(
            sprite->position, sprite->sector,
            { std::cos(radians) * movement, std::sin(radians) * movement },
            std::max(16.0, static_cast<double>(sprite->clipDistance) * 2.0),
            4.0 * 256.0, 4.0 * 256.0, 0x00010001u);
        std::uint32_t movementFlag = 0;
        if (moved.hitWall >= 0)
            movementFlag = 32768u + static_cast<std::uint32_t>(moved.hitWall);
        else if (moved.hitSprite >= 0)
            movementFlag = 49152u + static_cast<std::uint32_t>(moved.hitSprite);
        SetLuaNumber(state, data, "movement_flag", movementFlag);
        const std::int32_t homeSector = static_cast<std::int32_t>(
            LuaFieldNumber(state, data, "home_sector", -1.0));
        if (homeSector >= 0 && moved.sector != homeSector)
        {
            sprite->sector = static_cast<std::int16_t>(homeSector);
            sprite->xVelocity = 0;
            sprite->yVelocity = 0;
        } else
        {
            sprite->position = moved.position;
            sprite->sector = static_cast<std::int16_t>(moved.sector);
        }
        if (sprite->sector != previousSector)
            imports_->sprites->SetSector(spriteIndex, sprite->sector);
    }

    if (actors_)
    {
        const bool requestedFall =
            LuaFieldNumber(state, data, "falling") != 0.0;
        actors_->UpdateScriptActorVerticalMovement(
            spriteIndex, deltaSeconds, requestedFall);
        SetLuaNumber(state, data, "falling",
            actors_->IsFalling(spriteIndex) ? 1.0 : 0.0);
    }

    const double sizeStep = std::max(1.0, std::ceil(deltaSeconds * 26.0));
    const double targetXRepeat = LuaFieldNumber(state, data, "target_xrepeat", sprite->xRepeat);
    const double targetYRepeat = LuaFieldNumber(state, data, "target_yrepeat", sprite->yRepeat);
    const auto approachRepeat = [sizeStep](std::uint8_t current, double target)
    {
        const double value = current < target
            ? std::min(target, current + sizeStep)
            : std::max(target, current - sizeStep);
        return static_cast<std::uint8_t>(std::clamp(value, 0.0, 255.0));
    };
    sprite->xRepeat = approachRepeat(sprite->xRepeat, targetXRepeat);
    sprite->yRepeat = approachRepeat(sprite->yRepeat, targetYRepeat);

    lua_pop(state, 1); // persistent data table
    lua_getfield(state, absoluteContext, "sprite");
    if (lua_istable(state, -1))
    {
        const int spriteContext = lua_absindex(state, -1);
        SetLuaNumber(state, spriteContext, "x", sprite->position.x);
        SetLuaNumber(state, spriteContext, "y", sprite->position.y);
        SetLuaNumber(state, spriteContext, "z", sprite->position.z);
        SetLuaNumber(state, spriteContext, "sector", sprite->sector);
        SetLuaNumber(state, spriteContext, "angle", sprite->angle);
        SetLuaNumber(state, spriteContext, "texture", sprite->texture);
        SetLuaNumber(state, spriteContext, "xvel", sprite->xVelocity);
        SetLuaNumber(state, spriteContext, "yvel", sprite->yVelocity);
        SetLuaNumber(state, spriteContext, "zvel", sprite->zVelocity);
    }
    lua_pop(state, 1);
}

int Duke3DPlutoRuntime::LuaInclude(lua_State *state)
{
    auto *runtime = static_cast<Duke3DPlutoRuntime *>(
        lua_touserdata(state, lua_upvalueindex(1)));
    if (!runtime)
    {
        lua_pushboolean(state, false);
        lua_pushliteral(state, "Pluto runtime is not available");
        return 2;
    }

    const std::string path = LuaText(state, 1);
    std::string error;
    const bool loaded = runtime->ExecuteFile(path, &error);
    lua_pushboolean(state, loaded);
    lua_pushlstring(state, error.data(), error.size());
    return 2;
}

int Duke3DPlutoRuntime::LuaCommand(lua_State *state)
{
    auto *runtime = static_cast<Duke3DPlutoRuntime *>(
        lua_touserdata(state, lua_upvalueindex(1)));
    return runtime ? runtime->ExecuteCommand(state) : 0;
}

int Duke3DPlutoRuntime::LuaCondition(lua_State *state)
{
    auto *runtime = static_cast<Duke3DPlutoRuntime *>(
        lua_touserdata(state, lua_upvalueindex(1)));
    lua_pushboolean(state, runtime && runtime->EvaluateCondition(state));
    return 1;
}

int Duke3DPlutoRuntime::ExecuteCommand(lua_State *state)
{
    if (!imports_ || !imports_->world || !imports_->sprites)
        return 0;

    const int context = lua_absindex(state, 1);
    const std::string command = LuaText(state, 2);
    const int arguments = lua_absindex(state, 3);
    const std::size_t argumentCount = lua_istable(state, arguments)
        ? lua_rawlen(state, arguments) : 0;
    const auto number = [state, arguments](std::size_t index, double fallback = 0.0)
    {
        return LuaArrayNumber(state, arguments, index, fallback);
    };
    const auto string = [state, arguments](std::size_t index)
    {
        return LuaArrayText(state, arguments, index);
    };
    const auto getTile = [state](const char *name)
    {
        const int top = lua_gettop(state);
        std::int32_t tile = -1;
        lua_getglobal(state, "CON");
        if (lua_istable(state, -1))
        {
            lua_getfield(state, -1, "defines");
            if (lua_istable(state, -1))
            {
                lua_getfield(state, -1, name);
                tile = static_cast<std::int32_t>(LuaNumber(state, -1, -1.0));
            }
        }
        lua_settop(state, top);
        return tile;
    };
    const auto setDataNumber = [state, context](const char *field, double value)
    {
        lua_getfield(state, context, "data");
        if (lua_istable(state, -1)) SetLuaNumber(state, -1, field, value);
        lua_pop(state, 1);
    };
    const auto setDataText = [state, context](const char *field, const std::string &value)
    {
        lua_getfield(state, context, "data");
        if (lua_istable(state, -1)) SetLuaText(state, -1, field, value);
        lua_pop(state, 1);
    };
    const auto getVariable = [state, context](const std::string &name)
    {
        const int top = lua_gettop(state);
        double value = 0.0;
        lua_getglobal(state, "CON");
        lua_getfield(state, -1, "get_variable");
        lua_pushvalue(state, context);
        lua_pushlstring(state, name.data(), name.size());
        if (lua_pcall(state, 2, 1, 0) == LUA_OK)
            value = LuaNumber(state, -1);
        lua_settop(state, top);
        return value;
    };
    const auto setVariable = [state, context](const std::string &name, double value)
    {
        const int top = lua_gettop(state);
        lua_getglobal(state, "CON");
        lua_getfield(state, -1, "set_variable");
        lua_pushvalue(state, context);
        lua_pushlstring(state, name.data(), name.size());
        lua_pushnumber(state, value);
        const bool success = lua_pcall(state, 3, 0, 0) == LUA_OK;
        lua_settop(state, top);
        return success;
    };
    const auto getArray = [state, context](const std::string &name, std::int64_t index)
    {
        const int top = lua_gettop(state);
        double value = 0.0;
        lua_getglobal(state, "CON");
        lua_getfield(state, -1, "array_get");
        lua_pushvalue(state, context);
        lua_pushlstring(state, name.data(), name.size());
        lua_pushinteger(state, static_cast<lua_Integer>(index));
        if (lua_pcall(state, 3, 1, 0) == LUA_OK)
            value = LuaNumber(state, -1);
        lua_settop(state, top);
        return value;
    };
    const auto setArray = [state, context](const std::string &name,
                                           std::int64_t index, double value)
    {
        const int top = lua_gettop(state);
        lua_getglobal(state, "CON");
        lua_getfield(state, -1, "array_set");
        lua_pushvalue(state, context);
        lua_pushlstring(state, name.data(), name.size());
        lua_pushinteger(state, static_cast<lua_Integer>(index));
        lua_pushnumber(state, value);
        const bool success = lua_pcall(state, 4, 1, 0) == LUA_OK &&
            lua_toboolean(state, -1) != 0;
        lua_settop(state, top);
        return success;
    };
    const auto resizeArray = [state, context](const std::string &name,
                                               std::int64_t size)
    {
        const int top = lua_gettop(state);
        lua_getglobal(state, "CON");
        lua_getfield(state, -1, "array_resize");
        lua_pushvalue(state, context);
        lua_pushlstring(state, name.data(), name.size());
        lua_pushinteger(state, static_cast<lua_Integer>(size));
        const bool success = lua_pcall(state, 3, 1, 0) == LUA_OK &&
            lua_toboolean(state, -1) != 0;
        lua_settop(state, top);
        return success;
    };
    const auto arraySize = [state, context](const std::string &name)
    {
        const int top = lua_gettop(state);
        std::int64_t size = 0;
        lua_getglobal(state, "CON");
        lua_getfield(state, -1, "get_array");
        lua_pushvalue(state, context);
        lua_pushlstring(state, name.data(), name.size());
        if (lua_pcall(state, 2, 1, 0) == LUA_OK && lua_istable(state, -1))
        {
            lua_getfield(state, -1, "__size");
            size = static_cast<std::int64_t>(LuaNumber(state, -1));
        }
        lua_settop(state, top);
        return size;
    };

    const std::size_t spriteIndex = static_cast<std::size_t>(
        std::max(0.0, LuaFieldNumber(state, context, "index")));
    BuildSprite *sprite = imports_->sprites->Get(spriteIndex);
    if (!sprite) return 0;

    if (command == "debris")
    {
        if (actors_)
        {
            static const std::array<const char *, 15> WeaponTiles = {
                "RPGSPRITE", "CHAINGUNSPRITE", "DEVISTATORAMMO", "RPGAMMO",
                "RPGAMMO", "JETPACK", "SHIELD", "FIRSTAID", "STEROIDS",
                "RPGAMMO", "RPGAMMO", "RPGSPRITE", "RPGAMMO", "FREEZESPRITE",
                "FREEZEAMMO"
            };
            std::array<std::int32_t, 15> weaponTiles{};
            for (std::size_t index = 0; index < weaponTiles.size(); ++index)
                weaponTiles[index] = getTile(WeaponTiles[index]);
            actors_->SpawnDebris(spriteIndex,
                static_cast<std::int32_t>(number(0)),
                static_cast<std::int32_t>(number(1)),
                getTile("BLIMP"), getTile("SCRAP1"), weaponTiles,
                getTile("SCRAP6"), getTile("SCRAP5") + 3);
        }
        return 0;
    }
    if (command == "guts")
    {
        if (actors_ && player_)
            actors_->SpawnGuts(spriteIndex,
                static_cast<std::int32_t>(number(0)),
                static_cast<std::int32_t>(number(1)),
                static_cast<std::size_t>(std::max(0, player_->GetPlayerSpriteIndex())),
                getTile("COMMANDER"), getTile("JIBS2"));
        return 0;
    }
    if (command == "money" || command == "mail" || command == "paper")
    {
        if (actors_)
        {
            const char *name = command == "money" ? "MONEY" :
                (command == "mail" ? "MAIL" : "PAPER");
            actors_->SpawnScatter(spriteIndex, getTile(name),
                static_cast<std::int32_t>(number(0)));
        }
        return 0;
    }
    if (command == "lotsofglass")
    {
        if (actors_)
            actors_->SpawnSpriteGlass(spriteIndex, getTile("GLASSPIECES"),
                static_cast<std::int32_t>(number(0)));
        return 0;
    }
    if (command == "pstomp")
    {
        if (player_) player_->TryStartPstomp(spriteIndex);
        return 0;
    }
    if (command == "tip")
    {
        if (player_) player_->SetTipTimer(26);
        return 0;
    }
    if (command == "mikesnd")
    {
        const std::int32_t sound = sprite->yVelocity;
        if (sounds_ && sound >= 0 && sounds_->FindNumberedSound(sound) &&
            !sounds_->HasActiveSpriteNumberedSound(sound))
            sounds_->PlayNumberedAt(sound, sprite->position, sprite->sector, {},
                                    false, static_cast<std::int32_t>(spriteIndex));
        return 0;
    }
    if (command == "endofgame")
    {
        if (player_)
            player_->SetEndGameTimer(static_cast<std::int32_t>(number(0)));
        return 0;
    }
    if (command == "tossweapon")
    {
        // This game module currently has player slot zero only.
        // Atomic uses the actor sprite's yvel field to select the player.
        if (!player_ || !imports_->sprites || sprite->yVelocity != 0) return 0;

        const std::int32_t playerSpriteIndex = player_->GetPlayerSpriteIndex();
        const BuildSprite *playerSprite = playerSpriteIndex >= 0
            ? imports_->sprites->Get(static_cast<std::size_t>(playerSpriteIndex)) : nullptr;
        if (!playerSprite || playerSprite->sector < 0) return 0;

        // The original weapon table has a Hand Remote slot which this player
        // model does not expose. Expander maps to Atomic's final GROW_WEAPON slot.
        std::int32_t weaponSlot = 0;
        switch (player_->GetState().GetCurrentWeapon())
        {
        case Duke3DWeapon::Pistol: weaponSlot = 1; break;
        case Duke3DWeapon::Shotgun: weaponSlot = 2; break;
        case Duke3DWeapon::Chaingun: weaponSlot = 3; break;
        case Duke3DWeapon::RPG: weaponSlot = 4; break;
        case Duke3DWeapon::PipeBomb: weaponSlot = 5; break;
        case Duke3DWeapon::Shrinker: weaponSlot = 6; break;
        case Duke3DWeapon::Devastator: weaponSlot = 7; break;
        case Duke3DWeapon::TripMine: weaponSlot = 8; break;
        case Duke3DWeapon::FreezeRay: weaponSlot = 9; break;
        case Duke3DWeapon::Expander: weaponSlot = 11; break;
        default: return 0;
        }

        static constexpr std::array<const char *, 12> WeaponTiles = {
            "KNEE", "FIRSTGUNSPRITE", "SHOTGUNSPRITE", "CHAINGUNSPRITE",
            "RPGSPRITE", "HEAVYHBOMB", "SHRINKERSPRITE", "DEVISTATORSPRITE",
            "TRIPBOMBSPRITE", "FREEZESPRITE", "HEAVYHBOMB", "SHRINKERSPRITE"
        };

        // Atomic randomly drops the weapon or makes an RPG/pipe-bomb explosion.
        if ((random_() & 1u) != 0)
        {
            const std::int32_t tile = getTile(
                WeaponTiles[static_cast<std::size_t>(weaponSlot)]);
            if (tile < 0) return 0;

            BuildSprite dropped;
            dropped.position = playerSprite->position;
            dropped.sector = playerSprite->sector;
            dropped.clipDistance = 0;
            dropped.status = 1;
            dropped.texture = static_cast<std::int16_t>(tile);
            dropped.owner = static_cast<std::int16_t>(playerSpriteIndex);

            if (weaponSlot == 5)
            {
                // Atomic creates HEAVYHBOMB as a native status-two actor.
                dropped.status = 2;
                dropped.shade = -17;
                dropped.xRepeat = 9;
                dropped.yRepeat = 9;
                dropped.yVelocity = 4;
                dropped.flags = 257u;
                dropped.extra = static_cast<std::int16_t>(std::clamp(
                    getTile("HANDBOMB_WEAPON_STRENGTH"), 0, INT16_MAX));
            } else
            {
                // These weapon sprites use the raised, falling pickup setup.
                dropped.position.z -= 32.0 * 256.0;
                dropped.shade = -17;
                dropped.xRepeat = 32;
                dropped.yRepeat = 32;
                dropped.zVelocity = -1024;
                dropped.flags = static_cast<std::uint16_t>(random_() & 4u);
            }

            const std::int32_t droppedIndex = imports_->sprites->Create(dropped);
            if (droppedIndex < 0)
                throw std::runtime_error("Duke3D could not create the tossed weapon sprite");

            if (weaponSlot != 5 &&
                (!actors_ || !actors_->TrackActorSprite(
                    static_cast<std::size_t>(droppedIndex), true)))
                throw std::runtime_error(
                    "Duke3D could not register the tossed weapon's CON actor");
        } else if (weaponSlot == 4 || weaponSlot == 5)
        {
            const std::int32_t explosionTile = getTile("EXPLOSION2");
            if (explosionTile < 0) return 0;

            BuildSprite explosion;
            explosion.position = playerSprite->position;
            explosion.sector = playerSprite->sector;
            explosion.clipDistance = 0;
            explosion.angle = playerSprite->angle;
            const double floorZ = imports_->geometry->GetFloorZ(
                explosion.sector, explosion.position.x, explosion.position.y);
            explosion.position.z = std::min(
                explosion.position.z, floorZ - 12.0 * 256.0);
            explosion.status = 5;
            explosion.texture = static_cast<std::int16_t>(explosionTile);
            explosion.shade = -127;
            explosion.xRepeat = 48;
            explosion.yRepeat = 48;
            explosion.flags = static_cast<std::uint16_t>(128u | (random_() & 4u));
            explosion.owner = static_cast<std::int16_t>(playerSpriteIndex);
            if (imports_->sprites->Create(explosion) < 0)
                throw std::runtime_error("Duke3D could not create the tossweapon explosion");
        }
        return 0;
    }
    if (command == "set" || command == "add" || command == "sub" ||
        command == "mul" || command == "div" || command == "mod" ||
        command == "and" || command == "or" || command == "xor" ||
        command == "setvar" || command == "addvar" || command == "subvar" ||
        command == "mulvar" || command == "divvar" || command == "modvar" ||
        command == "andvar" || command == "orvar" || command == "xorvar" ||
        command == "shiftvarl" || command == "shiftvarr")
    {
        const std::string name = string(0);
        const double current = getVariable(name);
        const double operand = number(1);
        double value = operand;
        if (command == "add" || command == "addvar") value = current + operand;
        else if (command == "sub" || command == "subvar") value = current - operand;
        else if (command == "mul" || command == "mulvar") value = current * operand;
        else if (command == "div" || command == "divvar")
            value = operand == 0.0 ? current : std::trunc(current / operand);
        else if (command == "mod" || command == "modvar")
            value = operand == 0.0 ? current : std::fmod(current, operand);
        else if (command == "and" || command == "andvar")
            value = static_cast<std::int64_t>(current) & static_cast<std::int64_t>(operand);
        else if (command == "or" || command == "orvar")
            value = static_cast<std::int64_t>(current) | static_cast<std::int64_t>(operand);
        else if (command == "xor" || command == "xorvar")
            value = static_cast<std::int64_t>(current) ^ static_cast<std::int64_t>(operand);
        else if (command == "shiftvarl")
            value = static_cast<std::int64_t>(current) <<
                static_cast<std::int64_t>(std::clamp(operand, 0.0, 31.0));
        else if (command == "shiftvarr")
            value = static_cast<std::int64_t>(current) >>
                static_cast<std::int64_t>(std::clamp(operand, 0.0, 31.0));
        setVariable(name, value);
        return 0;
    }
    if (command == "setarray")
    {
        setArray(string(0), static_cast<std::int64_t>(number(1)), number(2));
        return 0;
    }
    if (command == "getarray")
    {
        setVariable(string(0), getArray(string(1), static_cast<std::int64_t>(number(2))));
        return 0;
    }
    if (command == "resizearray")
    {
        resizeArray(string(0), static_cast<std::int64_t>(number(1)));
        return 0;
    }
    if (command == "getarraysize")
    {
        setVariable(string(1), static_cast<double>(arraySize(string(0))));
        return 0;
    }
    if (command == "copyarray")
    {
        const std::string sourceName = string(0);
        const std::string destinationName = string(2);
        const std::int64_t sourceStart = static_cast<std::int64_t>(number(1));
        const std::int64_t destinationStart = static_cast<std::int64_t>(number(3));
        const std::int64_t count = std::clamp<std::int64_t>(
            static_cast<std::int64_t>(number(4)), 0, 262144);
        std::vector<double> copied;
        copied.reserve(static_cast<std::size_t>(count));
        for (std::int64_t index = 0; index < count; ++index)
            copied.push_back(getArray(sourceName, sourceStart + index));
        for (std::int64_t index = 0; index < count; ++index)
            setArray(destinationName, destinationStart + index,
                     copied[static_cast<std::size_t>(index)]);
        return 0;
    }
    if (command == "setarraysequence" || command == "getarraysequence")
    {
        const std::string arrayName = string(0);
        const std::int64_t start = static_cast<std::int64_t>(number(1));
        for (std::size_t index = 2; index < argumentCount; ++index)
        {
            const std::string variableName = string(index);
            if (command == "setarraysequence")
                setArray(arrayName, start + static_cast<std::int64_t>(index - 2),
                         getVariable(variableName));
            else
                setVariable(variableName, getArray(arrayName,
                    start + static_cast<std::int64_t>(index - 2)));
        }
        return 0;
    }
    if (command == "copy")
    {
        const auto readArrayReference = [](const std::string &reference,
                                           std::string &name, std::int64_t &index)
        {
            const std::size_t open = reference.find('[');
            const std::size_t close = reference.find(']', open == std::string::npos ? 0 : open + 1);
            if (open == std::string::npos || close != reference.size() - 1)
                return false;
            name = reference.substr(0, open);
            try
            {
                index = std::stoll(reference.substr(open + 1, close - open - 1));
            } catch (...)
            {
                return false;
            }
            return !name.empty() && index >= 0;
        };
        std::string sourceName;
        std::string destinationName;
        std::int64_t sourceIndex = 0;
        std::int64_t destinationIndex = 0;
        if (readArrayReference(string(0), sourceName, sourceIndex) &&
            readArrayReference(string(1), destinationName, destinationIndex))
        {
            const std::int64_t count = std::clamp<std::int64_t>(
                static_cast<std::int64_t>(number(2)), 0, 262144);
            std::vector<double> copied;
            copied.reserve(static_cast<std::size_t>(count));
            for (std::int64_t index = 0; index < count; ++index)
                copied.push_back(getArray(sourceName, sourceIndex + index));
            for (std::int64_t index = 0; index < count; ++index)
                setArray(destinationName, destinationIndex + index,
                         copied[static_cast<std::size_t>(index)]);
        }
        return 0;
    }
    if (command == "state")
    {
        const std::string name = string(0);
        setDataText("state", name);
        SetLuaText(state, context, "state", name);
        const int originalTop = lua_gettop(state);
        lua_getglobal(state, "CON");
        lua_getfield(state, -1, "states");
        lua_getfield(state, -1, name.c_str());
        if (lua_isfunction(state, -1))
        {
            lua_pushvalue(state, context);
            if (lua_pcall(state, 1, 0, 0) != LUA_OK)
            {
                std::cerr << "Duke3D Pluto state '" << name << "': "
                          << GetLuaError(state) << '\n';
            }
        }
        lua_settop(state, originalTop);
    } else if (command == "action")
    {
        const std::string name = string(0);
        setDataText("action", name);
        SetLuaText(state, context, "action", name);
        setDataNumber("action_tic", 0.0);
        setDataNumber("action_frame", 0.0);
        setDataNumber("action_count", 0.0);
        setDataNumber("action_base_tile", sprite->texture);
        sprite->lotag = 0;
        SetLuaNumber(state, context, "action_count", 0.0);
    } else if (command == "move")
    {
        if (argumentCount > 0)
        {
            const std::string name = string(0);
            const std::uint32_t moveFlags = static_cast<std::uint32_t>(
                std::max(0.0, number(1)));
            setDataText("move", name);
            setDataNumber("move_flags", moveFlags);
            setDataNumber("count", 0.0);
            sprite->hitag = static_cast<std::int16_t>(moveFlags & 0xffffu);
            if ((moveFlags & 8u) != 0)
            {
                std::uniform_int_distribution<std::int32_t> angle(0, 2047);
                sprite->angle = static_cast<std::int16_t>(angle(random_));
            }
            SetLuaText(state, context, "move", name);
            SetLuaNumber(state, context, "move_flags", moveFlags);
            const int originalTop = lua_gettop(state);
            lua_getglobal(state, "CON");
            lua_getfield(state, -1, "moves");
            lua_getfield(state, -1, name.c_str());
            if (lua_istable(state, -1))
            {
                setDataNumber("move_velocity", LuaArrayNumber(state, -1, 0));
                setDataNumber("move_vertical_velocity", LuaArrayNumber(state, -1, 1));
            }
            lua_settop(state, originalTop);
        }
    } else if (command == "ai")
    {
        const std::string name = string(0);
        setDataText("ai", name);
        SetLuaText(state, context, "ai", name);
        const int originalTop = lua_gettop(state);
        lua_getglobal(state, "CON");
        lua_getfield(state, -1, "ais");
        lua_getfield(state, -1, name.c_str());
        if (lua_istable(state, -1))
        {
            const std::string action = LuaFieldText(state, -1, "action");
            const std::string move = LuaFieldText(state, -1, "move");
            const std::uint32_t moveFlags = static_cast<std::uint32_t>(
                LuaFieldNumber(state, -1, "flags"));
            if (!action.empty())
            {
                setDataText("action", action);
                SetLuaText(state, context, "action", action);
                setDataNumber("action_tic", 0.0);
                setDataNumber("action_frame", 0.0);
                setDataNumber("action_count", 0.0);
                setDataNumber("action_base_tile", sprite->texture);
                sprite->lotag = 0;
                SetLuaNumber(state, context, "action_count", 0.0);
            }
            if (!move.empty())
            {
                setDataText("move", move);
                setDataNumber("move_flags", moveFlags);
                setDataNumber("count", 0.0);
                sprite->hitag = static_cast<std::int16_t>(moveFlags & 0xffffu);
                SetLuaText(state, context, "move", move);
                SetLuaNumber(state, context, "move_flags", moveFlags);
                const int aiTop = lua_gettop(state);
                lua_getglobal(state, "CON");
                lua_getfield(state, -1, "moves");
                lua_getfield(state, -1, move.c_str());
                if (lua_istable(state, -1))
                {
                    setDataNumber("move_velocity", LuaArrayNumber(state, -1, 0));
                    setDataNumber("move_vertical_velocity", LuaArrayNumber(state, -1, 1));
                }
                lua_settop(state, aiTop);
            }
        }
        lua_settop(state, originalTop);
    } else if (command == "strength" || command == "addstrength")
    {
        const std::int32_t current = actors_ ? actors_->GetHealth(spriteIndex) : sprite->extra;
        const std::int32_t requested = static_cast<std::int32_t>(number(0));
        const std::int32_t health = command == "strength"
            ? requested : std::max(0, current + requested);
        if (actors_) actors_->SetHealth(spriteIndex, health);
        sprite->extra = static_cast<std::int16_t>(std::clamp(
            health, 0, static_cast<std::int32_t>(INT16_MAX)));
        SetLuaNumber(state, context, "health", health);
    } else if (command == "addphealth")
    {
        if (player_) player_->Heal(static_cast<std::int32_t>(number(0)));
    } else if (command == "addammo")
    {
        if (player_)
        {
            static constexpr Duke3DAmmo AmmoTypes[] = {
                Duke3DAmmo::Bullets, Duke3DAmmo::Bullets, Duke3DAmmo::Shells,
                Duke3DAmmo::Bullets, Duke3DAmmo::Rockets, Duke3DAmmo::PipeBombs,
                Duke3DAmmo::ShrinkerCells, Duke3DAmmo::DevastatorRounds,
                Duke3DAmmo::TripMines, Duke3DAmmo::FreezerCells,
                Duke3DAmmo::ExpanderCells
            };
            const std::int32_t ammoIndex = static_cast<std::int32_t>(number(0, -1));
            if (ammoIndex >= 0 && static_cast<std::size_t>(ammoIndex) <
                sizeof(AmmoTypes) / sizeof(AmmoTypes[0]))
                player_->GetMutableState().AddAmmo(
                    AmmoTypes[static_cast<std::size_t>(ammoIndex)],
                    static_cast<std::int32_t>(number(1)));
        }
    } else if (command == "addweapon")
    {
        if (player_)
        {
            static constexpr Duke3DWeapon Weapons[] = {
                Duke3DWeapon::Kick, Duke3DWeapon::Pistol, Duke3DWeapon::Shotgun,
                Duke3DWeapon::Chaingun, Duke3DWeapon::RPG, Duke3DWeapon::PipeBomb,
                Duke3DWeapon::Shrinker, Duke3DWeapon::Devastator, Duke3DWeapon::TripMine,
                Duke3DWeapon::FreezeRay, Duke3DWeapon::Expander
            };
            static constexpr Duke3DAmmo WeaponAmmo[] = {
                Duke3DAmmo::Bullets, Duke3DAmmo::Bullets, Duke3DAmmo::Shells,
                Duke3DAmmo::Bullets, Duke3DAmmo::Rockets, Duke3DAmmo::PipeBombs,
                Duke3DAmmo::ShrinkerCells, Duke3DAmmo::DevastatorRounds,
                Duke3DAmmo::TripMines, Duke3DAmmo::FreezerCells,
                Duke3DAmmo::ExpanderCells
            };
            const std::int32_t weaponIndex = static_cast<std::int32_t>(number(0, -1));
            if (weaponIndex >= 0 && static_cast<std::size_t>(weaponIndex) <
                sizeof(Weapons) / sizeof(Weapons[0]))
            {
                Duke3DPlayerState &playerState = player_->GetMutableState();
                const Duke3DWeapon weapon = Weapons[static_cast<std::size_t>(weaponIndex)];
                playerState.UnlockWeapon(weapon);
                if (weaponIndex > 0 && static_cast<std::size_t>(weaponIndex) <
                    sizeof(WeaponAmmo) / sizeof(WeaponAmmo[0]))
                    playerState.AddAmmo(WeaponAmmo[static_cast<std::size_t>(weaponIndex)],
                                        static_cast<std::int32_t>(number(1)));

                if (weapons_) weapons_->SelectWeaponFromScript(weapon);
                else playerState.SelectWeapon(weapon);
            }
        }
    } else if (command == "addinventory")
    {
        if (player_)
        {
            Duke3DPlayerState &playerState = player_->GetMutableState();
            const std::int32_t item = static_cast<std::int32_t>(number(0, -1));
            const std::int32_t amount = static_cast<std::int32_t>(number(1, 1));
            const double duration = static_cast<double>(amount) / 26.0;
            switch (item)
            {
            case 0: playerState.SetSteroidsRemaining(duration); break;
            case 1: playerState.AddArmor(amount); break;
            case 2: playerState.SetScubaRemaining(duration); break;
            case 3: playerState.SetHoloDukeAmount(amount); break;
            case 4: playerState.SetJetpackRemaining(duration); break;
            case 6:
                if (sprite->palette == 0) playerState.AddKeycard(Duke3DKeycard::Red);
                else if (sprite->palette == 21) playerState.AddKeycard(Duke3DKeycard::Blue);
                else if (sprite->palette == 23) playerState.AddKeycard(Duke3DKeycard::Yellow);
                break;
            case 7: playerState.SetNightVisionRemaining(duration); break;
            case 9: playerState.AddInventory(Duke3DInventoryItem::Medkit, amount); break;
            case 10: playerState.SetBootsRemaining(duration); break;
            default: break;
            }
        }
    } else if (command == "shoot")
    {
        if (actors_)
        {
            const std::int32_t tile = static_cast<std::int32_t>(number(0, -1));
            const std::int32_t damage = static_cast<std::int32_t>(
                std::max(1.0, number(1, 8.0)));
            const double speed = std::max(1.0, number(2, 320.0));
            actors_->LaunchScriptProjectile(spriteIndex, tile, damage, speed);
        }
    } else if (command == "spawn")
    {
        if (imports_->sprites)
        {
            const std::int32_t tile = static_cast<std::int32_t>(number(0, -1));
            const std::int32_t count = 1;
            for (std::int32_t index = 0; index < count; ++index)
            {
                BuildSprite spawned;
                spawned.position = sprite->position;
                spawned.sector = sprite->sector;
                spawned.status = 1;
                spawned.texture = static_cast<std::int16_t>(std::clamp(
                    tile, 0, static_cast<std::int32_t>(INT16_MAX)));
                spawned.angle = static_cast<std::int16_t>((sprite->angle +
                    std::uniform_int_distribution<int>(-128, 128)(random_)) & 2047);
                spawned.xRepeat = 16;
                spawned.yRepeat = 16;
                spawned.clipDistance = 16;
                spawned.flags = 1u;
                spawned.owner = static_cast<std::int16_t>(std::min<std::size_t>(
                    spriteIndex, static_cast<std::size_t>(INT16_MAX)));
                const std::int32_t spawnedIndex = imports_->sprites->Create(spawned);
                if (spawnedIndex >= 0 && actors_)
                    actors_->TrackActorSprite(static_cast<std::size_t>(spawnedIndex));
            }
        }
    } else if (command == "hitradius")
    {
        if (actors_)
            actors_->ApplyRadiusDamage(sprite->position, sprite->sector,
                std::max(0.0, number(0)),
                static_cast<std::int32_t>(number(1)),
                static_cast<std::int32_t>(number(2)),
                static_cast<std::int32_t>(number(3)),
                static_cast<std::int32_t>(number(4)));
    } else if (command == "sound" || command == "soundonce" || command == "globalsound")
    {
        if (sounds_)
        {
            const std::int32_t sound = static_cast<std::int32_t>(number(0, -1));
            if (sound >= 0 &&
                (command != "soundonce" ||
                    !sounds_->HasActiveSpriteNumberedSound(sound)))
            {
                if (command == "globalsound")
                {
                    const std::int32_t playerSpriteIndex = player_
                        ? player_->GetPlayerSpriteIndex() : -1;
                    const BuildSprite *playerSprite =
                        playerSpriteIndex >= 0 && imports_->sprites
                            ? imports_->sprites->Get(
                                static_cast<std::size_t>(playerSpriteIndex))
                            : nullptr;
                    if (playerSprite)
                    {
                        sounds_->PlayNumberedAt(sound, playerSprite->position,
                            playerSprite->sector, {}, false, playerSpriteIndex);
                    }
                } else
                {
                    sounds_->PlayNumberedAt(sound, sprite->position, sprite->sector,
                        {}, false, static_cast<std::int32_t>(spriteIndex));
                }
            }
        }
    } else if (command == "stopsound")
    {
        if (sounds_)
            sounds_->StopLatestSpriteNumbered(
                static_cast<std::int32_t>(number(0, -1)));
    } else if (command == "cstat")
    {
        sprite->flags = static_cast<std::uint16_t>(std::clamp(number(0), 0.0, 65535.0));
    } else if (command == "cstator")
    {
        sprite->flags = static_cast<std::uint16_t>(sprite->flags |
            static_cast<std::uint16_t>(std::clamp(number(0), 0.0, 65535.0)));
    } else if (command == "clipdist")
    {
        sprite->clipDistance = static_cast<std::uint8_t>(std::clamp(number(0), 0.0, 255.0));
    } else if (command == "spritepal")
    {
        setDataNumber("tempang", sprite->palette);
        sprite->palette = static_cast<std::uint8_t>(std::clamp(number(0), 0.0, 255.0));
    } else if (command == "cactor")
    {
        sprite->texture = static_cast<std::int16_t>(std::clamp(
            number(0), 0.0, static_cast<double>(INT16_MAX)));
    } else if (command == "sizeat")
    {
        sprite->xRepeat = static_cast<std::uint8_t>(std::clamp(number(0), 0.0, 255.0));
        sprite->yRepeat = static_cast<std::uint8_t>(std::clamp(number(1), 0.0, 255.0));
        setDataNumber("target_xrepeat", sprite->xRepeat);
        setDataNumber("target_yrepeat", sprite->yRepeat);
    } else if (command == "sizeto")
    {
        setDataNumber("target_xrepeat", std::clamp(number(0), 0.0, 255.0));
        setDataNumber("target_yrepeat", std::clamp(number(1), 0.0, 255.0));
    } else if (command == "count")
    {
        setDataNumber("count", number(0));
        SetLuaNumber(state, context, "count", number(0));
    } else if (command == "resetcount")
    {
        setDataNumber("count", 0.0);
        SetLuaNumber(state, context, "count", 0.0);
    } else if (command == "resetactioncount")
    {
        setDataNumber("action_count", 0.0);
    } else if (command == "fall")
    {
        setDataNumber("falling", 1.0);
        sprite->zVelocity = 0;
        if (actors_) actors_->SetFalling(spriteIndex, true);
    } else if (command == "operate")
    {
        if (interactions_)
            interactions_->ActivateByTag(sprite->lotag, sprite->hitag);
    } else if (command == "pkick")
    {
        if (player_ && !player_->IsQuickKickActive())
            player_->StartQuickKick();
    } else if (command == "wackplayer")
    {
        if (player_) player_->WackView();
    } else if (command == "resetplayer")
    {
        if (player_) player_->Respawn();
    } else if (command == "quote")
    {
        const std::int32_t quoteId = static_cast<std::int32_t>(std::clamp(
            number(0), static_cast<double>(INT32_MIN), static_cast<double>(INT32_MAX)));
        const int originalTop = lua_gettop(state);
        lua_getglobal(state, "CON");
        lua_getfield(state, -1, "text");
        lua_getfield(state, -1, "definequote");
        lua_pushinteger(state, quoteId);
        lua_gettable(state, -2);
        const bool defined = lua_isstring(state, -1);
        const std::string message = defined ? LuaText(state, -1) : std::string();
        lua_settop(state, originalTop);
        if (defined) SetQuoteMessage(quoteId, message);
    } else if (command == "debug")
    {
        const std::string message = string(0);
        if (!message.empty()) SetMessage(message);
    } else if (command == "addkills")
    {
        if (actors_)
            actors_->AddKillCount(static_cast<std::int32_t>(
                std::clamp(number(0), 0.0, static_cast<double>(INT32_MAX))));
        setDataNumber("home_sector", -1.0);
    } else if (command == "getlastpal")
    {
        sprite->palette = static_cast<std::uint8_t>(std::clamp(
            LuaFieldNumber(state, context, "tempang"), 0.0, 255.0));
        setDataNumber("tempang", 0.0);
    } else if (command == "respawnhitag")
    {
        const std::int32_t respawnTile = getTile("RESPAWN");
        const std::int32_t transporterTile = getTile("TRANSPORTERSTAR");
        if (!monstersOff_ && respawnTile >= 0 && transporterTile >= 0)
        {
            const char *humanTiles[] = {
                "FEM1", "FEM2", "FEM3", "FEM4", "FEM5", "FEM6", "FEM7", "FEM8",
                "FEM9", "FEM10", "PODFEM1", "NAKED1", "STATUE"
            };
            bool human = false;
            for (const char *name : humanTiles)
            {
                if (getTile(name) == sprite->texture)
                {
                    human = true;
                    break;
                }
            }

            const std::int16_t respawnTag = human ? sprite->yVelocity : sprite->hitag;
            const bool hasRespawnTag = human ? respawnTag != 0 : respawnTag >= 0;
            if (hasRespawnTag)
            {
                const std::size_t markerCount = imports_->world->sprites.size();
                for (std::size_t markerIndex = 0; markerIndex < markerCount; ++markerIndex)
                {
                    BuildSprite *marker = imports_->sprites->Get(markerIndex);
                    if (!marker || marker->status != 11 || marker->texture != respawnTile ||
                        marker->lotag != respawnTag || marker->extra == 54)
                        continue;

                    const BuildSprite markerSprite = *marker;
                    BuildSprite transporter;
                    transporter.position = markerSprite.position;
                    transporter.position.z -= 32.0 * 256.0;
                    transporter.sector = markerSprite.sector;
                    transporter.status = 0;
                    transporter.texture = static_cast<std::int16_t>(transporterTile);
                    transporter.flags = 0;
                    transporter.palette = 0;
                    transporter.shade = 0;
                    transporter.clipDistance = 0;
                    transporter.xRepeat = 0;
                    transporter.yRepeat = 0;
                    transporter.xOffset = 0;
                    transporter.yOffset = 0;
                    transporter.angle = 0;
                    transporter.owner = static_cast<std::int16_t>(std::min<std::size_t>(
                        markerIndex, static_cast<std::size_t>(INT16_MAX)));
                    transporter.xVelocity = 0;
                    transporter.yVelocity = 0;
                    transporter.zVelocity = 0;
                    transporter.lotag = 0;
                    transporter.hitag = 0;
                    transporter.extra = 0;

                    if (imports_->sprites->Create(transporter) >= 0)
                    {
                        marker = imports_->sprites->Get(markerIndex);
                        if (marker) marker->extra = 54;
                    }
                }
            }
        }
    } else if (command == "sleeptime")
    {
        setDataNumber("sleep_time", std::max(0.0, number(0)));
    } else if (command == "palfrom")
    {
        if (player_)
            player_->SetPaletteFlash(
                static_cast<std::int32_t>(number(0)),
                static_cast<std::int32_t>(number(1)),
                static_cast<std::int32_t>(number(2)),
                static_cast<std::int32_t>(number(3)));
    } else if (command == "break" || command == "killit" || command == "nullop")
    {
        if (command == "killit")
        {
            if (actors_) actors_->Kill(spriteIndex);
            else imports_->sprites->Destroy(spriteIndex);
            SetLuaBoolean(state, context, "kill", true);
        }
    } else
    {
        ++unsupportedCommandCount_;
        std::cerr << "Duke3D Pluto: CON command '" << command
                  << "' is not implemented by the current game bridge\n";
    }

    return 0;
}



std::int64_t Duke3DPlutoRuntime::GetPlayerDistance(
    const BuildSprite &sprite) const noexcept
{
    if (!imports_ || !imports_->world)
        return std::numeric_limits<std::int64_t>::max();

    const BuildVector3 playerPosition = player_
        ? player_->GetPreviousPosition() : imports_->world->camera.position;
    const auto toBuildInteger = [](double value)
    {
        return static_cast<std::int64_t>(value);
    };
    const auto absolute = [](std::int64_t value)
    {
        return value < 0 ? -value : value;
    };

    // findplayer() measures the previous player position against the actor's
    // base, including the original 28-unit height adjustment.
    const std::int64_t distanceX = absolute(
        toBuildInteger(playerPosition.x) - toBuildInteger(sprite.position.x));
    const std::int64_t distanceY = absolute(
        toBuildInteger(playerPosition.y) - toBuildInteger(sprite.position.y));
    const std::int64_t distanceZ = absolute(
        toBuildInteger(playerPosition.z) - toBuildInteger(sprite.position.z) + 28 * 256);
    return distanceX + distanceY + (distanceZ >> 4);
}

bool Duke3DPlutoRuntime::CanShootTarget(
    const BuildSprite &sprite, std::size_t spriteIndex) const noexcept
{
    if (!imports_ || !imports_->world || !imports_->geometry)
        return false;

    const BuildWorld &world = *imports_->world;
    const std::int64_t playerDistance = GetPlayerDistance(sprite);
    if (playerDistance <= 1024)
        return true;

    // This is the integer approximation used by the original FindDistance2D.
    const auto findDistance2D = [&toBuildInteger, &absolute](
        const BuildVector3 &from, const BuildVector3 &to)
    {
        std::int64_t x = absolute(toBuildInteger(to.x) - toBuildInteger(from.x));
        std::int64_t y = absolute(toBuildInteger(to.y) - toBuildInteger(from.y));
        if (x < y)
            std::swap(x, y);

        const std::int64_t combinedY = y + (y >> 1);
        return x - (x >> 5) - (x >> 7) +
            (combinedY >> 2) + (combinedY >> 6);
    };

    const bool badGuy = actors_ && actors_->IsBadGuy(spriteIndex);
    const bool largeEnemy = badGuy && sprite.xRepeat > 56;
    const double minimumDistance = largeEnemy ? 3084.0 : 768.0;
    const std::int32_t angleOffset = largeEnemy ? 48 : 16;
    constexpr double FullTurn = 6.28318530717958647692;
    constexpr double MaximumRayDistance = static_cast<double>(1u << 30u);
    constexpr std::int64_t DukeHitScanGoal = (1LL << 29) - 1;
    constexpr std::uint32_t DukeHitscanClipMask = 0x00010001u;

    struct ShotResult
    {
        double distance = 0.0;
        bool hitSameTile = false;
        bool hitOneSidedWall = false;
    };

    const auto shootAtAngle = [this, &world, &sprite, &findDistance2D, badGuy,
        FullTurn, MaximumRayDistance, DukeHitScanGoal, DukeHitscanClipMask](std::int32_t offset)
    {
        const std::int32_t angle = (static_cast<std::int32_t>(sprite.angle) + offset) & 2047;
        const double radians = static_cast<double>(angle) * FullTurn / 2048.0;
        BuildVector3 origin = sprite.position;
        if (badGuy)
            origin.z -= 42.0 * 256.0;

        const BuildVector3 direction{ std::cos(radians), std::sin(radians), 0.0 };
        const BuildRayHit hit = imports_->geometry->HitScan(
            origin, sprite.sector, direction, MaximumRayDistance, true,
            DukeHitscanClipMask);

        if (!hit.hit)
        {
            const BuildVector3 hitGoal{
                static_cast<double>(DukeHitScanGoal),
                static_cast<double>(DukeHitScanGoal),
                origin.z
            };
            return ShotResult{
                static_cast<double>(findDistance2D(origin, hitGoal)), false, false
            };
        }

        bool hitSameTile = false;
        if (hit.type == BuildRayHit::Type::Sprite && hit.sprite >= 0 &&
            static_cast<std::size_t>(hit.sprite) < world.sprites.size())
        {
            hitSameTile = world.sprites[static_cast<std::size_t>(hit.sprite)].texture ==
                sprite.texture;
        }

        bool hitOneSidedWall = false;
        if (badGuy && hit.type == BuildRayHit::Type::Wall && hit.wall >= 0 &&
            static_cast<std::size_t>(hit.wall) < world.walls.size())
        {
            hitOneSidedWall =
                (world.walls[static_cast<std::size_t>(hit.wall)].flags & 16u) != 0;
        }

        const std::int64_t hitDistance = findDistance2D(origin, hit.position);

        // The original helper returns 1<<30 for an enemy that hits a one-sided
        // wall. The CON condition treats that as a distant hit on the angled
        // retries, but only the first ray has the explicit success shortcut.
        const double returnedDistance = hitOneSidedWall
            ? static_cast<double>(1u << 30u) : hitDistance;
        return ShotResult{ returnedDistance, hitSameTile, hitOneSidedWall };
    };

    const auto passes = [](const ShotResult &shot, double requiredDistance)
    {
        return shot.distance > requiredDistance && !shot.hitSameTile;
    };

    const ShotResult forward = shootAtAngle(0);
    if (forward.hitOneSidedWall)
        return true;
    if (!passes(forward, minimumDistance))
        return false;

    const ShotResult angledRight = shootAtAngle(angleOffset);
    if (!passes(angledRight, minimumDistance))
        return false;

    const ShotResult angledLeft = shootAtAngle(-angleOffset);
    return passes(angledLeft, 768.0);
}

bool Duke3DPlutoRuntime::EvaluateCondition(lua_State *state)
{
    if (!imports_ || !imports_->world || !imports_->geometry)
        return false;
    const int context = lua_absindex(state, 1);
    const std::string condition = LuaText(state, 2);
    const int arguments = lua_absindex(state, 3);
    const std::size_t spriteIndex = static_cast<std::size_t>(
        std::max(0.0, LuaFieldNumber(state, context, "index")));
    const BuildSprite *sprite = imports_->sprites
        ? imports_->sprites->Get(spriteIndex) : nullptr;
    if (!sprite) return false;

    const auto argument = [state, arguments](std::size_t index, double fallback = 0.0)
    {
        return LuaArrayNumber(state, arguments, index, fallback);
    };
    const BuildCamera &camera = imports_->world->camera;
    const std::int64_t playerDistance = GetPlayerDistance(*sprite);
    const BuildSprite *holoDuke = player_ ? player_->GetHoloDukeSprite() : nullptr;
    const BuildSprite *playerSprite = player_ && player_->GetPlayerSpriteIndex() >= 0
        ? imports_->sprites->Get(static_cast<std::size_t>(player_->GetPlayerSpriteIndex()))
        : nullptr;

    const std::string action = LuaFieldText(state, context, "action");
    const std::string move = LuaFieldText(state, context, "move");
    const std::string ai = LuaFieldText(state, context, "ai");
    const double spawnedByTile = LuaFieldNumber(state, context, "spawned_by_tile", -1.0);
    const std::int32_t health = actors_ ? actors_->GetHealth(spriteIndex) : sprite->extra;
    const std::int32_t playerHealth = player_ ? player_->GetState().GetHealth() : 0;
    const BuildSector *sector = sprite->sector >= 0 &&
        static_cast<std::size_t>(sprite->sector) < imports_->world->sectors.size()
        ? &imports_->world->sectors[static_cast<std::size_t>(sprite->sector)] : nullptr;
    const BuildVerticalRange zRange = imports_->geometry->GetZRange(
        sprite->position, sprite->sector, 0.0, 0xffffffffu);
    const double floorDistance = zRange.floorZ - sprite->position.z;
    const double ceilingDistance = sprite->position.z - zRange.ceilingZ;

    if (condition == "ifrnd")
    {
        const double chance = argument(0);
        if (!std::isfinite(chance) || chance < 0.0) return false;
        if (chance >= 255.0) return true;

        const std::uint32_t threshold = 255u -
            static_cast<std::uint32_t>(chance);
        const std::uint32_t randomValue =
            std::uniform_int_distribution<std::uint32_t>(0, 255)(random_);
        return randomValue >= threshold;
    }
    if (condition == "ifcansee")
    {
        const BuildSprite *target = playerSprite;
        if (holoDuke)
        {
            BuildVector3 hologramProbe = sprite->position;
            hologramProbe.z -= static_cast<double>(
                random_() & ((32u << 8) - 1u));
            if (imports_->geometry->CanSee(
                    hologramProbe, sprite->sector,
                    holoDuke->position, holoDuke->sector))
                target = holoDuke;
        }

        const BuildVector3 targetPosition = target
            ? BuildVector3{ target->position.x, target->position.y,
                            target->position.z - 24.0 * 256.0 }
            : camera.position;
        const std::int32_t targetSector = target ? target->sector : camera.sector;
        BuildVector3 source = sprite->position;
        source.z -= static_cast<double>(random_() & (47u << 8));
        return imports_->geometry->CanSee(
            source, sprite->sector, targetPosition, targetSector);
    }
    if (condition == "ifcanseetarget")
    {
        BuildVector3 source = sprite->position;
        source.z -= static_cast<double>((random_() & 41u) << 8);
        return imports_->geometry->CanSee(
            source, sprite->sector, camera.position, camera.sector);
    }
    if (condition == "ifcanshoottarget")
        return CanShootTarget(*sprite, spriteIndex);
    if (condition == "ifhitweapon")
        return LuaFieldNumber(state, context, "damaged") != 0.0;
    if (condition == "ifpdistl") return playerDistance < argument(0);
    if (condition == "ifpdistg") return playerDistance > argument(0);
    if (condition == "ifai") return ai == LuaArrayText(state, arguments, 0);
    if (condition == "ifaction") return action == LuaArrayText(state, arguments, 0);
    if (condition == "ifmove") return move == LuaArrayText(state, arguments, 0);
    if (condition == "ifactioncount")
        return LuaFieldNumber(state, context, "action_count") >= argument(0);
    if (condition == "ifvarl" || condition == "ifvarg" || condition == "ifvare" ||
        condition == "ifvarn" || condition == "ifvarand" || condition == "ifvaror" ||
        condition == "ifvarxor")
    {
        const std::string name = LuaArrayText(state, arguments, 0);
        const int top = lua_gettop(state);
        lua_getglobal(state, "CON");
        lua_getfield(state, -1, "get_variable");
        lua_pushvalue(state, context);
        lua_pushlstring(state, name.data(), name.size());
        double value = 0.0;
        if (lua_pcall(state, 2, 1, 0) == LUA_OK)
            value = LuaNumber(state, -1);
        lua_settop(state, top);
        const double expected = argument(1);
        if (condition == "ifvarl") return value < expected;
        if (condition == "ifvarg") return value > expected;
        if (condition == "ifvare") return value == expected;
        if (condition == "ifvarn") return value != expected;
        const std::int64_t left = static_cast<std::int64_t>(value);
        const std::int64_t right = static_cast<std::int64_t>(expected);
        if (condition == "ifvarand") return (left & right) != 0;
        if (condition == "ifvaror") return (left | right) != 0;
        return (left ^ right) != 0;
    }
    if (condition == "ifwasweapon")
        return spawnedByTile == argument(0);
    if (condition == "if")
        return argument(0) != 0.0;
    if (condition == "ifcount")
        return LuaFieldNumber(state, context, "count") >= argument(0);
    if (condition == "ifactor")
        return sprite->texture == static_cast<std::int32_t>(argument(0));
    if (condition == "ifstrength") return health <= argument(0);
    if (condition == "ifspawnedby")
        return spawnedByTile == argument(0);
    if (condition == "ifgapzl")
        return (zRange.floorZ - zRange.ceilingZ) / 256.0 < argument(0);
    if (condition == "iffloordistl")
        return floorDistance <= argument(0) * 256.0;
    if (condition == "ifceilingdistl")
        return ceilingDistance <= argument(0) * 256.0;
    if (condition == "ifoutside")
        return sector && (sector->ceilingFlags & 1u) != 0;
    if (condition == "ifmultiplayer") return false; // This module currently runs single-player only.
    if (condition == "ifbulletnear")
    {
        const BuildSprite *mutableSprite = imports_->sprites
            ? imports_->sprites->Get(spriteIndex) : nullptr;
        if (!mutableSprite || mutableSprite->sector < 0) return false;

        const std::int64_t actorDirectionX =
            imports_->world->sineTable[static_cast<std::size_t>(
                (mutableSprite->angle + 512) & 2047)];
        const std::int64_t actorDirectionY =
            imports_->world->sineTable[static_cast<std::size_t>(
                mutableSprite->angle & 2047)];
        for (const BuildSprite &weapon : imports_->world->sprites)
        {
            if (weapon.status != 4 || weapon.sector != mutableSprite->sector ||
                weapon.owner == static_cast<std::int16_t>(spriteIndex))
                continue;

            const std::int64_t offsetX = static_cast<std::int64_t>(
                weapon.position.x - mutableSprite->position.x);
            const std::int64_t offsetY = static_cast<std::int64_t>(
                weapon.position.y - mutableSprite->position.y);
            if (actorDirectionX * offsetX + actorDirectionY * offsetY < 0)
                continue;

            const std::int64_t weaponDirectionX =
                imports_->world->sineTable[static_cast<std::size_t>(
                    (weapon.angle + 512) & 2047)];
            const std::int64_t weaponDirectionY =
                imports_->world->sineTable[static_cast<std::size_t>(
                    weapon.angle & 2047)];
            if (weaponDirectionX * offsetX +
                weaponDirectionY * offsetY >= 0)
                continue;

            const std::int64_t crossProduct =
                weaponDirectionX * offsetY - weaponDirectionY * offsetX;
            if (std::abs(crossProduct) >= 65536LL * 64LL)
                continue;

            mutableSprite->angle = static_cast<std::int16_t>(
                (mutableSprite->angle - 512 -
                 static_cast<std::int32_t>(random_() & 1024u)) & 2047);
            return true;
        }
        return false;
    }
    if (condition == "ifrespawn")
    {
        const bool badGuy = actors_ && actors_->IsBadGuy(spriteIndex);
        if (badGuy) return respawnMonsters_;

        static constexpr const char *InventoryTiles[] = {
            "FIRSTAID", "STEROIDS", "HEATSENSOR", "BOOTS",
            "JETPACK", "HOLODUKE", "AIRTANK"
        };
        for (const char *name : InventoryTiles)
            if (GetDefineValue(name) == sprite->texture)
                return respawnInventory_;
        return respawnItems_;
    }
    if (condition == "ifnosounds")
        return !sounds_ || !sounds_->HasFirstSpriteOwnerForActor(
            static_cast<std::int32_t>(spriteIndex));
    if (condition == "ifawayfromwall")
    {
        const BuildVector2 corners[] = {
            { sprite->position.x + 108.0, sprite->position.y + 108.0 },
            { sprite->position.x - 108.0, sprite->position.y - 108.0 },
            { sprite->position.x + 108.0, sprite->position.y - 108.0 },
            { sprite->position.x - 108.0, sprite->position.y + 108.0 }
        };
        return std::all_of(std::begin(corners), std::end(corners),
            [this, sprite](const BuildVector2 &point)
            {
                return imports_->geometry->FindSector(point, sprite->sector) ==
                    sprite->sector;
            });
    }
    if (condition == "ifinspace" || condition == "ifinouterspace")
    {
        if (!sector || sector->ceilingPalette != 0) return false;
        const bool ceiling = condition == "ifinspace";
        const std::uint16_t flags = ceiling ? sector->ceilingFlags : sector->floorFlags;
        const std::int16_t texture = ceiling ? sector->ceilingTexture : sector->floorTexture;
        if ((flags & 1u) == 0) return false;
        const std::int32_t moonSky = GetDefineValue("MOONSKY1");
        const std::int32_t bigOrbit = GetDefineValue("BIGORBIT1");
        return texture == moonSky || texture == bigOrbit;
    }
    if (condition == "ifonwater")
        return sector && sector->lotag == 1 &&
            std::abs(sprite->position.z - sector->floorZ) < 32.0 * 256.0;
    if (condition == "ifinwater")
        return sector && sector->lotag == 2;
    if (condition == "ifnotmoving")
    {
        lua_getfield(state, context, "data");
        const std::uint32_t movementFlag = static_cast<std::uint32_t>(
            LuaFieldNumber(state, -1, "movement_flag"));
        lua_pop(state, 1);
        return (movementFlag & 0xc000u) > 0x4000u;
    }
    if (condition == "ifspritepal") return sprite->palette == argument(0);
    if (condition == "ifphealthl") return playerHealth < argument(0);
    if (condition == "ifdead") return health <= 0;
    if (condition == "ifsquished")
    {
        if (!sector || sector->lotag == 23) return false;
        const std::int64_t floorCeilingDistance =
            static_cast<std::int64_t>(sector->floorZ) - sector->ceilingZ;
        if (sprite->palette == 1)
            return false;
        if (floorCeilingDistance >= 12LL * 256LL)
            return false;
        if (actors_ && actors_->IsBadGuy(spriteIndex))
        {
            if (BuildSprite *mutableSprite = imports_->sprites->Get(spriteIndex))
                mutableSprite->xVelocity = 0;
        }
        return true;
    }
    if (condition == "ifhitspace")
        return (player_ && player_->IsUseHeld()) ||
            LuaFieldNumber(state, context, "hitspace") != 0.0;
    if (condition == "ifactornotstayput")
    {
        lua_getfield(state, context, "data");
        const bool notStayPut = LuaFieldNumber(state, -1, "home_sector", -1.0) < 0.0;
        lua_pop(state, 1);
        return notStayPut;
    }
    if (condition == "ifpinventory")
    {
        if (!player_) return false;
        const std::int32_t item = static_cast<std::int32_t>(argument(0));
        const std::int32_t expected = static_cast<std::int32_t>(argument(1));
        const auto &playerState = player_->GetState();
        switch (item)
        {
        case 0:
            return static_cast<std::int32_t>(
                std::lround(playerState.GetSteroidsRemaining() * 26.0)) != expected;
        case 1:
            return playerState.GetArmor() != playerState.GetMaximumHealth();
        case 2:
            return static_cast<std::int32_t>(
                std::lround(playerState.GetScubaRemaining() * 26.0)) != expected;
        case 3:
            return playerState.GetHoloDukeAmount() != expected;
        case 4:
            return static_cast<std::int32_t>(
                std::lround(playerState.GetJetpackRemaining() * 26.0)) != expected;
        case 6:
        {
            if (sprite->palette == 0)
                return playerState.HasKeycard(Duke3DKeycard::Red);
            if (sprite->palette == 21)
                return playerState.HasKeycard(Duke3DKeycard::Blue);
            if (sprite->palette == 23)
                return playerState.HasKeycard(Duke3DKeycard::Yellow);
            return false;
        }
        case 7:
            return static_cast<std::int32_t>(
                std::lround(playerState.GetNightVisionRemaining() * 26.0)) != expected;
        case 9:
            return playerState.GetInventoryCount(Duke3DInventoryItem::Medkit) != expected;
        case 10:
            return static_cast<std::int32_t>(
                std::lround(playerState.GetBootsRemaining() * 26.0)) != expected;
        default:
            return false;
        }
    }
    if (condition == "ifgotweaponce")
        return false; // The original only uses this in cooperative multiplayer, which is not supported yet.
    if (condition == "ifangdiffl")
    {
        std::int32_t difference = (camera.angle - sprite->angle) & 2047;
        if (difference > 1023) difference -= 2048;
        return std::abs(difference) <= argument(0);
    }
    if (condition == "ifp")
    {
        const std::uint32_t mask = static_cast<std::uint32_t>(
            std::max(0.0, LuaNumber(state, 3)));
        if (!player_ || mask == 0) return false;

        const double actorXVelocity = sprite->xVelocity;
        const double steroidTics = player_->GetState().GetSteroidsRemaining() * 26.0;
        const std::int32_t angleToActor = imports_->geometry->GetAngle(
            static_cast<std::int32_t>(sprite->position.x - camera.position.x),
            static_cast<std::int32_t>(sprite->position.y - camera.position.y));
        std::int32_t facingDifference = (angleToActor - camera.angle) & 2047;
        if (facingDifference > 1023) facingDifference -= 2048;

        bool matched = false;
        if ((mask & 1u) && actorXVelocity >= 0.0 && actorXVelocity < 8.0) matched = true;
        if ((mask & 2u) && actorXVelocity >= 8.0 && !player_->IsRunning()) matched = true;
        if ((mask & 4u) && actorXVelocity >= 8.0 && player_->IsRunning()) matched = true;
        if ((mask & 8u) && player_->IsGrounded() && player_->IsCrouching()) matched = true;
        if ((mask & 16u) && player_->GetJumpingCounter() == 0 &&
            !player_->IsGrounded() && player_->GetVerticalVelocity() > 2048) matched = true;
        if ((mask & 32u) && player_->GetJumpingCounter() > 348) matched = true;
        if ((mask & 64u) && camera.position.z < sprite->position.z - (48.0 * 256.0)) matched = true;
        if ((mask & 128u) && actorXVelocity <= -8.0 && !player_->IsRunning()) matched = true;
        if ((mask & 256u) && actorXVelocity <= -8.0 && player_->IsRunning()) matched = true;
        if ((mask & 512u) && player_->IsKicking()) matched = true;
        if ((mask & 1024u) && player_->GetPlayerSpriteXRepeat() < 32) matched = true;
        if ((mask & 2048u) && player_->GetState().GetJetpackRemaining() > 0.0) matched = true;
        if ((mask & 4096u) && steroidTics > 0.0 && steroidTics < 400.0) matched = true;
        if ((mask & 8192u) && player_->IsGrounded()) matched = true;
        if ((mask & 16384u) && player_->GetPlayerSpriteXRepeat() > 32 &&
            player_->GetState().GetHealth() > 0 &&
            player_->GetEndGameTimer() == 0) matched = true;
        if ((mask & 32768u) && player_->GetState().GetHealth() <= 0) matched = true;
        if ((mask & 65536u) && std::abs(facingDifference) < 128) matched = true;
        return matched;
    }

    return false;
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

void Duke3DPlutoRuntime::UnbindGameplaySystems() noexcept
{
    actors_ = nullptr;
    weapons_ = nullptr;
    sounds_ = nullptr;
}

void Duke3DPlutoRuntime::ResetMapActors() noexcept
{
    if (!state_) return;
    lua_getglobal(state_, "CON");
    if (lua_istable(state_, -1))
    {
        lua_newtable(state_);
        lua_setfield(state_, -2, "actor_state");
    }
    lua_pop(state_, 1);
}

bool Duke3DPlutoRuntime::BindGameplaySystems(
    Duke3DActorSystem &actors, Duke3DWeaponSystem *weapons,
    Duke3DSoundBank *sounds, std::string *error)
{
    if (!state_ || !imports_ || !imports_->world || !imports_->sprites)
    {
        if (error) *error = "Pluto runtime and game services must be initialized before binding actors";
        return false;
    }

    actors_ = &actors;
    weapons_ = weapons;
    sounds_ = sounds;
    ResetMapActors();
    actors.SetEffectTiles(GetDefineValue("JIBS6"), GetDefineValue("BLOODPOOL"),
                          GetDefineValue("DUKELEG"), GetDefineValue("DUKETORSO"),
                          GetDefineValue("DUKEGUN"));
    actors.SetSpaceTiles(GetDefineValue("MOONSKY1"), GetDefineValue("BIGORBIT1"));

    const int startupTop = lua_gettop(state_);
    lua_getglobal(state_, "CON");
    if (lua_istable(state_, -1))
    {
        lua_getfield(state_, -1, "startup_values");
        if (lua_istable(state_, -1))
        {
            const std::int32_t maximumHealth = static_cast<std::int32_t>(
                std::clamp(LuaArrayNumber(state_, -1, 2, 100.0), 1.0, 32767.0));
            const std::int32_t startingArmor = static_cast<std::int32_t>(
                std::clamp(LuaArrayNumber(state_, -1, 3, 100.0), 0.0, 32767.0));
            if (player_)
            {
                player_->GetMutableState().SetMaximumHealth(maximumHealth);
                player_->GetMutableState().SetStartingArmor(startingArmor);
            }

            if (player_)
            {
                Duke3DPlayerState &playerState = player_->GetMutableState();
                const auto maximumAmmo = [](lua_State *state, std::size_t index)
                {
                    return static_cast<std::int32_t>(std::clamp(
                        LuaArrayNumber(state, -1, index, 999.0), 0.0, 999.0));
                };
                playerState.SetMaximumAmmo(Duke3DAmmo::Bullets,
                    std::max(maximumAmmo(state_, 15), maximumAmmo(state_, 17)));
                playerState.SetMaximumAmmo(Duke3DAmmo::Shells, maximumAmmo(state_, 16));
                playerState.SetMaximumAmmo(Duke3DAmmo::Rockets, maximumAmmo(state_, 18));
                playerState.SetMaximumAmmo(Duke3DAmmo::PipeBombs, maximumAmmo(state_, 19));
                playerState.SetMaximumAmmo(Duke3DAmmo::ShrinkerCells, maximumAmmo(state_, 20));
                playerState.SetMaximumAmmo(Duke3DAmmo::DevastatorRounds, maximumAmmo(state_, 21));
                playerState.SetMaximumAmmo(Duke3DAmmo::TripMines, maximumAmmo(state_, 22));
                playerState.SetMaximumAmmo(Duke3DAmmo::FreezerCells, maximumAmmo(state_, 23));
                playerState.SetMaximumAmmo(Duke3DAmmo::ExpanderCells, maximumAmmo(state_, 24));
            }

            const std::int32_t gravity = static_cast<std::int32_t>(std::clamp(
                LuaArrayNumber(state_, -1, 7, 176.0), 0.0, 32767.0));
            actors.SetGravityConstant(gravity);
        }
    }
    lua_settop(state_, startupTop);

    lua_getglobal(state_, "CON");
    lua_getfield(state_, -1, "actors");
    if (lua_istable(state_, -1))
    {
        const int actorTable = lua_absindex(state_, -1);
        lua_pushnil(state_);
        while (lua_next(state_, actorTable) != 0)
        {
            const lua_Integer tile = lua_tointeger(state_, -2);
            if (lua_istable(state_, -1) &&
                tile >= 0 && tile <= std::numeric_limits<std::int16_t>::max())
            {
                lua_getfield(state_, -1, "strength");
                lua_Integer strength = lua_isinteger(state_, -1)
                    ? lua_tointeger(state_, -1) : 1;
                lua_pop(state_, 1);

                Duke3DActorDefinition definition;
                definition.tile = static_cast<std::int32_t>(tile);
                definition.health = static_cast<std::int32_t>(
                    std::clamp<lua_Integer>(strength > 0 ? strength : 1, 1, 32767));
                definition.moveSpeed = 0.0;
                definition.attackRange = 96.0;
                definition.detectionRange = 4096.0;
                definition.collisionRadius = 96.0;
                definition.scriptControlled = true;
                const std::int32_t actorType = static_cast<std::int32_t>(
                    LuaFieldNumber(state_, -1, "actor_type"));
                definition.badGuy = (actorType & 3) != 0;
                if (!actors.RegisterDefinition(definition))
                {
                    lua_settop(state_, 0);
                    if (error) *error = "a CON actor could not be registered with the Duke3D actor system";
                    return false;
                }
            }
            lua_pop(state_, 1);
        }
    }
    lua_pop(state_, 2);

    actors.BuildActorsFromMap();
    if (error) error->clear();
    return true;
}

void Duke3DPlutoRuntime::FixedUpdate(double deltaSeconds)
{
    if (!state_ || !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0) return;
    ExecuteActorScripts(deltaSeconds);
    lua_pushnumber(state_, deltaSeconds);
    CallEvent("tick", 1);
}

const std::string &Duke3DPlutoRuntime::GetMessage() const noexcept
{
    return message_;
}

void Duke3DPlutoRuntime::SetMessage(std::string message, bool forceWhenDisabled)
{
    if (!messagesEnabled_ && !forceWhenDisabled) return;
    if (message.size() > MaximumMessageLength)
        message.resize(MaximumMessageLength);
    message_ = std::move(message);
    activeQuoteId_ = -1;
    ++messageSerial_;
}

bool Duke3DPlutoRuntime::SetQuoteMessage(std::int32_t quoteId, std::string message)
{
    if (!messagesEnabled_) return false;
    const bool activeQuoteHasPriority = activeQuoteId_ == 115 || activeQuoteId_ == 116;
    const bool newQuoteHasPriority = quoteId == 115 || quoteId == 116;
    if (activeQuoteHasPriority && !newQuoteHasPriority) return false;

    if (message.size() > MaximumMessageLength)
        message.resize(MaximumMessageLength);
    message_ = std::move(message);
    activeQuoteId_ = quoteId;
    ++messageSerial_;
    return true;
}

void Duke3DPlutoRuntime::ClearQuotePriority() noexcept
{
    activeQuoteId_ = -1;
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

bool Duke3DPlutoRuntime::HasMusicDefinitions() const noexcept
{
    if (!state_) return false;
    const int top = lua_gettop(state_);
    bool found = false;
    lua_getglobal(state_, "CON");
    if (lua_istable(state_, -1))
    {
        lua_getfield(state_, -1, "music");
        if (lua_istable(state_, -1))
        {
            lua_pushnil(state_);
            found = lua_next(state_, -2) != 0;
            if (found) lua_pop(state_, 2);
        }
    }
    lua_settop(state_, top);
    return found;
}

bool Duke3DPlutoRuntime::GetMusicTrack(std::int32_t volume, std::int32_t level,
                                       std::string &track) const
{
    track.clear();
    if (!state_ || volume < 0 || volume > 255 || level < 0 || level > 10)
        return false;

    const int top = lua_gettop(state_);
    bool found = false;
    lua_getglobal(state_, "CON");
    if (lua_istable(state_, -1))
    {
        lua_getfield(state_, -1, "music");
        if (lua_istable(state_, -1))
        {
            lua_geti(state_, -1, static_cast<lua_Integer>(volume));
            if (lua_istable(state_, -1))
            {
                // Original level numbers start at zero; Lua arrays start at one.
                lua_geti(state_, -1, static_cast<lua_Integer>(level + 1));
                const char *value = lua_tostring(state_, -1);
                if (value && *value)
                {
                    track = value;
                    found = true;
                }
            }
        }
    }
    lua_settop(state_, top);
    return found;
}

bool Duke3DPlutoRuntime::GetMusicTrackForMap(const std::string &mapName,
                                             std::string &track) const
{
    track.clear();
    if (!state_ || mapName.empty()) return false;

    const auto normalize = [](std::string value)
    {
        std::replace(value.begin(), value.end(), '\\', '/');
        const std::size_t separator = value.find_last_of('/');
        if (separator != std::string::npos) value.erase(0, separator + 1);
        const std::size_t extension = value.find_last_of('.');
        if (extension != std::string::npos) value.erase(extension);
        std::transform(value.begin(), value.end(), value.begin(),
            [](unsigned char character)
            {
                return static_cast<char>(std::toupper(character));
            });
        return value;
    };
    const std::string wanted = normalize(mapName);
    if (wanted.empty()) return false;

    const auto parseIndex = [](const std::string &value, std::size_t start,
                               std::size_t end, std::int32_t &result)
    {
        if (start >= end) return false;
        std::int32_t parsed = 0;
        for (std::size_t index = start; index < end; ++index)
        {
            const unsigned char character = static_cast<unsigned char>(value[index]);
            if (!std::isdigit(character)) return false;
            if (parsed > 100000) return false;
            parsed = parsed * 10 + static_cast<std::int32_t>(character - '0');
        }
        result = parsed;
        return true;
    };

    const int top = lua_gettop(state_);
    bool found = false;
    std::int32_t matchedVolume = -1;
    std::int32_t matchedLevel = -1;
    lua_getglobal(state_, "CON");
    if (lua_istable(state_, -1))
    {
        lua_getfield(state_, -1, "levels");
        if (lua_istable(state_, -1))
        {
            const int levelsIndex = lua_absindex(state_, -1);
            lua_pushnil(state_);
            while (lua_next(state_, levelsIndex) != 0)
            {
                bool matches = false;
                if (lua_istable(state_, -1))
                {
                    lua_getfield(state_, -1, "filename");
                    const char *filename = lua_tostring(state_, -1);
                    matches = filename && normalize(filename) == wanted;
                    lua_pop(state_, 1);
                }

                if (matches)
                {
                    const char *keyText = lua_tostring(state_, -2);
                    const std::string key = keyText ? keyText : "";
                    const std::size_t separator = key.find(':');
                    if (separator != std::string::npos &&
                        parseIndex(key, 0, separator, matchedVolume) &&
                        parseIndex(key, separator + 1, key.size(), matchedLevel))
                        found = true;
                }

                lua_pop(state_, 1);
                if (found)
                {
                    lua_pop(state_, 1);
                    break;
                }
            }
        }
    }
    lua_settop(state_, top);
    return found && GetMusicTrack(matchedVolume, matchedLevel, track);
}

std::int32_t Duke3DPlutoRuntime::GetDefineValue(const std::string &name) const noexcept
{
    if (!state_ || name.empty()) return -1;
    std::string key = name;
    std::transform(key.begin(), key.end(), key.begin(),
        [](unsigned char character)
        {
            return static_cast<char>(std::toupper(character));
        });
    const int top = lua_gettop(state_);
    std::int32_t value = -1;
    lua_getglobal(state_, "CON");
    if (lua_istable(state_, -1))
    {
        lua_getfield(state_, -1, "defines");
        if (lua_istable(state_, -1))
        {
            lua_getfield(state_, -1, key.c_str());
            value = static_cast<std::int32_t>(LuaNumber(state_, -1, -1.0));
        }
    }
    lua_settop(state_, top);
    return value;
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
