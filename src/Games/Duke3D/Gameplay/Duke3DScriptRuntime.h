#pragma once

#include "../Duke3DPlayerState.h"
#include <SDK/BuildGame.h>

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

class Duke3DPlayerController;
class Duke3DWorldInteraction;

// This small event language gives map authors a safe way to add game rules.
// It is a new format for this port, not an implementation of the original CON language.
class Duke3DScriptRuntime final
{
public:
    bool Initialize(const BuildGameImports &imports,
                    Duke3DPlayerController &player,
                    Duke3DWorldInteraction &interactions);
    bool LoadFromText(const BuildGameImports &imports,
                      Duke3DPlayerController &player,
                      Duke3DWorldInteraction &interactions,
                      const std::string &source,
                      std::string *error = nullptr);
    void Shutdown() noexcept;

    void TriggerMapStart();
    bool TriggerUse(std::int16_t lotag, std::int16_t hitag);
    void TriggerActorKilled();
    void TriggerPickupCollected();
    void FixedUpdate(double deltaSeconds);

    const std::string &GetMessage() const noexcept;
    // Changes every time a message is posted, even when the text repeats, so
    // the HUD can restart its display timer.
    std::uint32_t GetMessageSerial() const noexcept { return messageSerial_; }
    void SetMessage(std::string message);
    const std::map<std::string, std::int32_t> &GetVariables() const noexcept;
    bool RestoreVariables(const std::map<std::string, std::int32_t> &variables);

private:
    enum class EventType : std::uint8_t
    {
        MapStart,
        Use,
        ActorKilled,
        PickupCollected,
        Tick
    };

    enum class Operation : std::uint8_t
    {
        Message,
        GiveHealth,
        GiveArmor,
        GiveAmmo,
        GiveWeapon,
        GiveInventory,
        Set,
        Add,
        IfEqual,
        Jump,
        Activate
    };

    struct Instruction
    {
        Operation operation = Operation::Message;
        std::string text;
        std::int32_t first = 0;
        std::int32_t second = 0;
        Duke3DAmmo ammo = Duke3DAmmo::Bullets;
        Duke3DWeapon weapon = Duke3DWeapon::Pistol;
        Duke3DInventoryItem inventoryItem = Duke3DInventoryItem::Medkit;
        std::size_t jumpTarget = 0;
    };

    struct Event
    {
        EventType type = EventType::MapStart;
        std::int16_t lotag = 0;
        std::int16_t hitag = -1;
        double interval = 0.0;
        double elapsed = 0.0;
        std::vector<Instruction> instructions;
    };

    bool Parse(const std::string &source, std::string *error);
    bool RunEvent(Event &event);
    void RunMatching(EventType type);
    bool RunUseEvents(std::int16_t lotag, std::int16_t hitag);
    bool Execute(const Instruction &instruction);

    const BuildGameImports *imports_ = nullptr;
    Duke3DPlayerController *player_ = nullptr;
    Duke3DWorldInteraction *interactions_ = nullptr;
    std::vector<Event> events_;
    std::map<std::string, std::int32_t> variables_;
    std::string message_;
    std::uint32_t messageSerial_ = 0;
};
