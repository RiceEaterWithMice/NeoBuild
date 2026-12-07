#pragma once

#include <SDK/BuildGame.h>

#include <cstddef>
#include <cstdint>
#include <map>
#include <random>
#include <set>
#include <string>

struct lua_State;
struct BuildSprite;
class Duke3DPlayerController;
class Duke3DWorldInteraction;
class Duke3DActorSystem;
class Duke3DWeaponSystem;
class Duke3DSoundBank;

class Duke3DPlutoRuntime final
{
public:
    bool Initialize(const BuildGameImports &imports,
                    Duke3DPlayerController &player,
                    Duke3DWorldInteraction &interactions,
                    std::string *error = nullptr);
    void Shutdown() noexcept;

    void TriggerMapStart();
    bool TriggerUse(std::int16_t lotag, std::int16_t hitag);
    void TriggerActorKilled();
    void TriggerPickupCollected();
    void FixedUpdate(double deltaSeconds);
    bool BindGameplaySystems(Duke3DActorSystem &actors,
                             Duke3DWeaponSystem *weapons = nullptr,
                             Duke3DSoundBank *sounds = nullptr,
                             std::string *error = nullptr);
    void UnbindGameplaySystems() noexcept;
    void ResetMapActors() noexcept;
    void SetMonstersOff(bool enabled) noexcept { monstersOff_ = enabled; }
    void SetRespawnOptions(bool monsters, bool items, bool inventory) noexcept
    {
        respawnMonsters_ = monsters;
        respawnItems_ = items;
        respawnInventory_ = inventory;
    }

    const std::string &GetMessage() const noexcept;
    std::uint32_t GetMessageSerial() const noexcept { return messageSerial_; }
    void SetMessagesEnabled(bool enabled) noexcept { messagesEnabled_ = enabled; }
    bool AreMessagesEnabled() const noexcept { return messagesEnabled_; }
    void SetMessage(std::string message, bool forceWhenDisabled = false);
    bool SetQuoteMessage(std::int32_t quoteId, std::string message);
    void ClearQuotePriority() noexcept;
    const std::map<std::string, std::int32_t> &GetVariables() const noexcept;
    bool RestoreVariables(const std::map<std::string, std::int32_t> &variables);
    bool GetConFileText(const std::string &fileName, std::string &source) const;
    std::int32_t GetDefineValue(const std::string &name) const noexcept;
    bool HasMusicDefinitions() const noexcept;
    bool GetMusicTrack(std::int32_t volume, std::int32_t level,
                       std::string &track) const;
    bool GetMusicTrackForMap(const std::string &mapName,
                             std::string &track) const;

private:
    static int LuaMessage(lua_State *state);
    static int LuaActivate(lua_State *state);
    static int LuaCommand(lua_State *state);
    static int LuaCondition(lua_State *state);
    static int LuaInclude(lua_State *state);

    int ExecuteCommand(lua_State *state);
    bool EvaluateCondition(lua_State *state);
    std::int64_t GetPlayerDistance(const BuildSprite &sprite) const noexcept;
    bool CanShootTarget(const BuildSprite &sprite, std::size_t spriteIndex) const noexcept;
    void ExecuteActorScripts(double deltaSeconds);
    void ExecuteActorScriptsTic(double deltaSeconds);
    void UpdateScriptAction(lua_State *state, int context, std::size_t spriteIndex);
    void UpdateScriptMovement(lua_State *state, int context,
                              std::size_t spriteIndex, double deltaSeconds);

    bool LoadGeneratedFiles(std::string *error);
    bool ExecuteFile(const std::string &path, std::string *error);
    bool CallEvent(const char *name, int argumentCount, bool *result = nullptr);
    void RefreshVariables() const;

    const BuildGameImports *imports_ = nullptr;
    Duke3DPlayerController *player_ = nullptr;
    Duke3DWorldInteraction *interactions_ = nullptr;
    Duke3DActorSystem *actors_ = nullptr;
    Duke3DWeaponSystem *weapons_ = nullptr;
    Duke3DSoundBank *sounds_ = nullptr;
    lua_State *state_ = nullptr;
    mutable std::map<std::string, std::int32_t> variables_;
    std::string message_;
    std::uint32_t messageSerial_ = 0;
    std::int32_t activeQuoteId_ = -1;
    bool messagesEnabled_ = true;
    std::uint32_t unsupportedCommandCount_ = 0;
    bool monstersOff_ = false;
    bool respawnMonsters_ = false;
    bool respawnItems_ = false;
    bool respawnInventory_ = false;
    double scriptTicAccumulator_ = 0.0;
    std::mt19937 random_{ 0xD3D3D3u };
    std::set<std::string> loadedGeneratedFiles_;
    std::set<std::string> loadingGeneratedFiles_;
};
