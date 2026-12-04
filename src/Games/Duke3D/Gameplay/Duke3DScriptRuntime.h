/**
 * @file Duke3DScriptRuntime.h
 * @brief Reads and runs the game script data used by Duke3D.
 */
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
/**
 * @brief Reads and runs the game script data used by Duke3D.
 */
class Duke3DScriptRuntime final
{
public:
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @param player The player value used by this operation.
     * @param interactions The interactions value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports,
                    Duke3DPlayerController &player,
                    Duke3DWorldInteraction &interactions);
    /**
     * @brief Loads from text from the configured game data.
     * @param imports Engine services supplied when the game module starts.
     * @param player The player value used by this operation.
     * @param interactions The interactions value used by this operation.
     * @param source The source value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadFromText(const BuildGameImports &imports,
                      Duke3DPlayerController &player,
                      Duke3DWorldInteraction &interactions,
                      const std::string &source,
                      std::string *error = nullptr);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;

    /**
     * @brief Handles trigger map start for this object.
     */
    void TriggerMapStart();
    /**
     * @brief Handles trigger use for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool TriggerUse(std::int16_t lotag, std::int16_t hitag);
    /**
     * @brief Handles trigger actor killed for this object.
     */
    void TriggerActorKilled();
    /**
     * @brief Handles trigger pickup collected for this object.
     */
    void TriggerPickupCollected();
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void FixedUpdate(double deltaSeconds);

    /**
     * @brief Returns the current message.
     * @return Reference to the current message.
     */
    const std::string &GetMessage() const noexcept;
    /**
     * @brief Sets the message to the value supplied by the caller.
     * @param message Text to show to the player.
     */
    void SetMessage(std::string message);
    /**
     * @brief Returns the current variables.
     * @return Reference to the current variables.
     */
    const std::map<std::string, std::int32_t> &GetVariables() const noexcept;
    /**
     * @brief Handles restore variables for this object.
     * @param variables The variables value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RestoreVariables(const std::map<std::string, std::int32_t> &variables);

private:
    /**
     * @brief Lists the values used for event type.
     */
    enum class EventType : std::uint8_t
    {
        MapStart,
        Use,
        ActorKilled,
        PickupCollected,
        Tick
    };

    /**
     * @brief Lists the values used for operation.
     */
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

    /**
     * @brief Stores the instruction data used by this part of NeoBuild.
     */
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

    /**
     * @brief Stores the event data used by this part of NeoBuild.
     */
    struct Event
    {
        EventType type = EventType::MapStart;
        std::int16_t lotag = 0;
        std::int16_t hitag = -1;
        double interval = 0.0;
        double elapsed = 0.0;
        std::vector<Instruction> instructions;
    };

    /**
     * @brief Handles parse for this object.
     * @param source The source value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Parse(const std::string &source, std::string *error);
    /**
     * @brief Handles run event for this object.
     * @param event Input event received from the host.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RunEvent(Event &event);
    /**
     * @brief Handles run matching for this object.
     * @param type Damage or event type to apply.
     */
    void RunMatching(EventType type);
    /**
     * @brief Handles run use events for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RunUseEvents(std::int16_t lotag, std::int16_t hitag);
    /**
     * @brief Handles execute for this object.
     * @param instruction The instruction value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Execute(const Instruction &instruction);

    const BuildGameImports *imports_ = nullptr;
    Duke3DPlayerController *player_ = nullptr;
    Duke3DWorldInteraction *interactions_ = nullptr;
    std::vector<Event> events_;
    std::map<std::string, std::int32_t> variables_;
    std::string message_;
};
