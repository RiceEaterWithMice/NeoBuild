#pragma once

#include <SDK/BuildGame.h>

#include <cstdint>
#include <map>
#include <string>

struct lua_State;
class Duke3DPlayerController;
class Duke3DWorldInteraction;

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

    const std::string &GetMessage() const noexcept;
    std::uint32_t GetMessageSerial() const noexcept { return messageSerial_; }
    void SetMessage(std::string message);
    const std::map<std::string, std::int32_t> &GetVariables() const noexcept;
    bool RestoreVariables(const std::map<std::string, std::int32_t> &variables);
    bool GetConFileText(const std::string &fileName, std::string &source) const;

private:
    static int LuaMessage(lua_State *state);
    static int LuaActivate(lua_State *state);

    bool LoadGeneratedFiles(std::string *error);
    bool ExecuteFile(const std::string &path, std::string *error);
    bool CallEvent(const char *name, int argumentCount, bool *result = nullptr);
    void RefreshVariables() const;

    const BuildGameImports *imports_ = nullptr;
    Duke3DPlayerController *player_ = nullptr;
    Duke3DWorldInteraction *interactions_ = nullptr;
    lua_State *state_ = nullptr;
    mutable std::map<std::string, std::int32_t> variables_;
    std::string message_;
    std::uint32_t messageSerial_ = 0;
};
