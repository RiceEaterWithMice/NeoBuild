/**
 * @file Duke3DScriptRuntime.cpp
 * @brief Reads and runs the game script data used by Duke3D.
 */
#include "Duke3DScriptRuntime.h"

#include "Duke3DDataFile.h"
#include "Duke3DPlayerController.h"
#include "Duke3DWorldInteraction.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <utility>

/**
 * @brief Groups the anonymous helpers used by this file.
 */
namespace
{
constexpr std::size_t MaximumEvents = 128;
constexpr std::size_t MaximumInstructionsPerEvent = 256;
constexpr std::size_t MaximumInstructionSteps = 256;
constexpr std::size_t MaximumVariables = 64;
constexpr std::size_t MaximumConditionalDepth = 16;
constexpr std::size_t MaximumMessageLength = 160;

/**
 * @brief Handles lowercase for this part of Duke3D.
 * @param value Value to set or check.
 * @return The lowercase value.
 */
std::string Lowercase(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c)
    {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

/**
 * @brief Handles parse number for this part of Duke3D.
 * @param text The text value used by this operation.
 * @param value Value to set or check.
 * @return true when the operation succeeds; otherwise false.
 */
bool ParseNumber(const std::string &text, std::int32_t &value)
{
    return Duke3DParseInteger(text, value);
}

/**
 * @brief Handles parse positive double for this part of Duke3D.
 * @param text The text value used by this operation.
 * @param value Value to set or check.
 * @return true when the operation succeeds; otherwise false.
 */
bool ParsePositiveDouble(const std::string &text, double &value)
{
    try
    {
        std::size_t used = 0;
        value = std::stod(text, &used);
        return used == text.size() && std::isfinite(value) && value > 0.0;
    /**
     * @brief Handles catch for this part of Duke3D.
     * @return The catch value.
     */
    } catch (...)
    {
        return false;
    }
}

/**
 * @brief Checks whether name is true.
 * @param value Value to set or check.
 * @return true when the condition is met; otherwise false.
 */
bool IsName(const std::string &value)
{
    if (value.empty() || value.size() > 32) return false;
    return std::all_of(value.begin(), value.end(), [](unsigned char c)
    {
        return std::isalnum(c) || c == '_';
    });
}

/**
 * @brief Handles parse ammo for this part of Duke3D.
 * @param name The name value used by this operation.
 * @param ammo Ammunition count to read or change.
 * @return true when the operation succeeds; otherwise false.
 */
bool ParseAmmo(const std::string &name, Duke3DAmmo &ammo)
{
    const std::string value = Lowercase(name);
    if (value == "bullets") ammo = Duke3DAmmo::Bullets;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "shells") ammo = Duke3DAmmo::Shells;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "rockets") ammo = Duke3DAmmo::Rockets;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "pipebombs") ammo = Duke3DAmmo::PipeBombs;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "shrinker") ammo = Duke3DAmmo::ShrinkerCells;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "devastator") ammo = Duke3DAmmo::DevastatorRounds;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "tripmines") ammo = Duke3DAmmo::TripMines;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "freezer") ammo = Duke3DAmmo::FreezerCells;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "expander") ammo = Duke3DAmmo::ExpanderCells;
    else return false;
    return true;
}

/**
 * @brief Handles parse inventory item for this part of Duke3D.
 * @param name The name value used by this operation.
 * @param item Inventory item or world object to use.
 * @return true when the operation succeeds; otherwise false.
 */
bool ParseInventoryItem(const std::string &name, Duke3DInventoryItem &item)
{
    const std::string value = Lowercase(name);
    if (value == "medkit") item = Duke3DInventoryItem::Medkit;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "steroids") item = Duke3DInventoryItem::Steroids;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "jetpack") item = Duke3DInventoryItem::Jetpack;
    else return false;
    return true;
}

/**
 * @brief Handles parse weapon for this part of Duke3D.
 * @param name The name value used by this operation.
 * @param weapon Weapon to use or update.
 * @return true when the operation succeeds; otherwise false.
 */
bool ParseWeapon(const std::string &name, Duke3DWeapon &weapon)
{
    const std::string value = Lowercase(name);
    if (value == "kick") weapon = Duke3DWeapon::Kick;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "pistol") weapon = Duke3DWeapon::Pistol;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "shotgun") weapon = Duke3DWeapon::Shotgun;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "chaingun") weapon = Duke3DWeapon::Chaingun;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "rpg") weapon = Duke3DWeapon::RPG;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "pipebomb") weapon = Duke3DWeapon::PipeBomb;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "shrinker") weapon = Duke3DWeapon::Shrinker;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "devastator") weapon = Duke3DWeapon::Devastator;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "tripmine") weapon = Duke3DWeapon::TripMine;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "freezer") weapon = Duke3DWeapon::FreezeRay;
    /**
     * @brief Handles if for this part of Duke3D.
     * @param value Value to set or check.
     * @return The if value.
     */
    else if (value == "expander") weapon = Duke3DWeapon::Expander;
    else return false;
    return true;
}

/**
 * @brief Handles tokenize for this part of Duke3D.
 * @param line The line value used by this operation.
 * @param valid The valid value used by this operation.
 * @return The tokenize value.
 */
std::vector<std::string> Tokenize(const std::string &line, bool &valid)
{
    std::vector<std::string> tokens;
    std::string token;
    bool quoted = false;
    bool escaping = false;
    bool tokenStarted = false;
    valid = true;

    for (char character : line)
    {
        if (escaping)
        {
            /**
             * @brief Handles push_back for this part of Duke3D.
             * @param character The character value used by this operation.
             * @return The push_back value.
             */
            token.push_back(character);
            escaping = false;
            tokenStarted = true;
            continue;
        }
        if (quoted && character == '\\')
        {
            escaping = true;
            continue;
        }
        if (character == '"')
        {
            quoted = !quoted;
            tokenStarted = true;
            continue;
        }
        if (!quoted && character == '#') break;
        if (!quoted && std::isspace(static_cast<unsigned char>(character)))
        {
            if (tokenStarted)
            {
                /**
                 * @brief Handles push_back for this part of Duke3D.
                 * @param token The token value used by this operation.
                 * @return The push_back value.
                 */
                tokens.push_back(token);
                /**
                 * @brief Handles clear for this part of Duke3D.
                 * @return The clear value.
                 */
                token.clear();
                tokenStarted = false;
            }
            continue;
        }
        /**
         * @brief Handles push_back for this part of Duke3D.
         * @param character The character value used by this operation.
         * @return The push_back value.
         */
        token.push_back(character);
        tokenStarted = true;
    }

    if (quoted || escaping)
    {
        valid = false;
        return {};
    }
    if (tokenStarted) tokens.push_back(token);
    return tokens;
}
}

bool Duke3DScriptRuntime::Initialize(const BuildGameImports &imports,
                                    Duke3DPlayerController &player,
                                    Duke3DWorldInteraction &interactions)
{
    imports_ = &imports;
    player_ = &player;
    interactions_ = &interactions;
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    events_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    variables_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    message_.clear();

    std::string source;
    if (!Duke3DReadTextFile(imports, "DUKE3D.SCRIPT", source))
        return true;

    std::string error;
    if (!Parse(source, &error))
    {
        std::cerr << "Duke3D script: " << error << '\n';
        /**
         * @brief Handles clear for this part of Duke3D.
         * @return The clear value.
         */
        events_.clear();
        return false;
    }
    return true;
}

bool Duke3DScriptRuntime::LoadFromText(const BuildGameImports &imports,
                                       Duke3DPlayerController &player,
                                       Duke3DWorldInteraction &interactions,
                                       const std::string &source,
                                       std::string *error)
{
    imports_ = &imports;
    player_ = &player;
    interactions_ = &interactions;
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    events_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    variables_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    message_.clear();
    return Parse(source, error);
}

void Duke3DScriptRuntime::Shutdown() noexcept
{
    imports_ = nullptr;
    player_ = nullptr;
    interactions_ = nullptr;
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    events_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    variables_.clear();
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    message_.clear();
}

void Duke3DScriptRuntime::TriggerMapStart()
{
    /**
     * @brief Handles run matching for this part of Duke3D.
     * @param MapStart The map start value used by this operation.
     * @return The run matching value.
     */
    RunMatching(EventType::MapStart);
}

bool Duke3DScriptRuntime::TriggerUse(std::int16_t lotag, std::int16_t hitag)
{
    return RunUseEvents(lotag, hitag);
}

void Duke3DScriptRuntime::TriggerActorKilled()
{
    /**
     * @brief Handles run matching for this part of Duke3D.
     * @param ActorKilled The actor killed value used by this operation.
     * @return The run matching value.
     */
    RunMatching(EventType::ActorKilled);
}

void Duke3DScriptRuntime::TriggerPickupCollected()
{
    /**
     * @brief Handles run matching for this part of Duke3D.
     * @param PickupCollected The pickup collected value used by this operation.
     * @return The run matching value.
     */
    RunMatching(EventType::PickupCollected);
}

void Duke3DScriptRuntime::FixedUpdate(double deltaSeconds)
{
    if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0) return;

    for (Event &event : events_)
    {
        if (event.type != EventType::Tick || event.interval <= 0.0) continue;
        event.elapsed += std::min(deltaSeconds, 10.0);
        std::size_t runs = 0;
        while (event.elapsed >= event.interval && runs < 4)
        {
            event.elapsed -= event.interval;
            /**
             * @brief Handles run event for this part of Duke3D.
             * @param event Input event received from the host.
             * @return The run event value.
             */
            RunEvent(event);
            ++runs;
        }
    }
}

/**
 * @brief Returns the current message.
 * @return The get message value.
 */
const std::string &Duke3DScriptRuntime::GetMessage() const noexcept
{
    return message_;
}

void Duke3DScriptRuntime::SetMessage(std::string message)
{
    if (message.size() > MaximumMessageLength) message.resize(MaximumMessageLength);
    message_ = std::move(message);
}

/**
 * @brief Returns the current variables.
 * @return The get variables value.
 */
const std::map<std::string, std::int32_t> &Duke3DScriptRuntime::GetVariables() const noexcept
{
    return variables_;
}

bool Duke3DScriptRuntime::RestoreVariables(
    const std::map<std::string, std::int32_t> &variables)
{
    if (variables.size() > MaximumVariables) return false;
    for (const auto &entry : variables)
        if (!IsName(entry.first)) return false;
    variables_ = variables;
    return true;
}

bool Duke3DScriptRuntime::Parse(const std::string &source, std::string *error)
{
    /**
     * @brief Handles clear for this part of Duke3D.
     * @return The clear value.
     */
    events_.clear();
    if (source.size() > 1024u * 1024u)
    {
        if (error) *error = "script is larger than the 1 MiB limit";
        return false;
    }
    /**
     * @brief Handles input for this part of Duke3D.
     * @param source The source value used by this operation.
     * @return The input value.
     */
    std::istringstream input(source);
    std::string line;
    Event *currentEvent = nullptr;
    std::size_t lineNumber = 0;

    /**
     * @brief Stores or manages the conditional data used by this part of the project.
     */
    struct Conditional
    {
        std::size_t ifIndex = 0;
        std::size_t elseIndex = std::numeric_limits<std::size_t>::max();
    };
    std::vector<Conditional> conditionals;

    const auto fail = [this, error, &lineNumber](const std::string &reason)
    {
        /**
         * @brief Handles clear for this part of Duke3D.
         * @return The clear value.
         */
        events_.clear();
        if (error) *error = "line " + std::to_string(lineNumber) + ": " + reason;
        return false;
    };

    while (std::getline(input, line))
    {
        ++lineNumber;
        bool valid = true;
        const std::vector<std::string> tokens = Tokenize(line, valid);
        if (!valid) return fail("unfinished quoted text");
        if (tokens.empty()) continue;

        const std::string command = Lowercase(tokens[0]);
        if (command == "event")
        {
            if (currentEvent) return fail("events cannot be nested");
            if (events_.size() >= MaximumEvents) return fail("too many events");
            if (tokens.size() < 2) return fail("event name is missing");

            Event event;
            const std::string name = Lowercase(tokens[1]);
            if (name == "map_start" && tokens.size() == 2)
                event.type = EventType::MapStart;
            /**
             * @brief Handles if for this part of Duke3D.
             * @param name The name value used by this operation.
             * @return The if value.
             */
            else if (name == "actor_killed" && tokens.size() == 2)
                event.type = EventType::ActorKilled;
            /**
             * @brief Handles if for this part of Duke3D.
             * @param name The name value used by this operation.
             * @return The if value.
             */
            else if (name == "pickup_collected" && tokens.size() == 2)
                event.type = EventType::PickupCollected;
            /**
             * @brief Handles if for this part of Duke3D.
             * @param name The name value used by this operation.
             * @return The if value.
             */
            else if (name == "use" && (tokens.size() == 3 || tokens.size() == 4))
            {
                std::int32_t lotag = 0;
                std::int32_t hitag = -1;
                if (!ParseNumber(tokens[2], lotag) ||
                    (tokens.size() == 4 && !ParseNumber(tokens[3], hitag)) ||
                    lotag < INT16_MIN || lotag > INT16_MAX ||
                    hitag < -1 || hitag > INT16_MAX)
                    return fail("use event tags are invalid");
                event.type = EventType::Use;
                event.lotag = static_cast<std::int16_t>(lotag);
                event.hitag = static_cast<std::int16_t>(hitag);
            /**
             * @brief Handles if for this part of Duke3D.
             * @param name The name value used by this operation.
             * @return The if value.
             */
            } else if (name == "tick" && tokens.size() == 3)
            {
                if (!ParsePositiveDouble(tokens[2], event.interval) || event.interval > 3600.0)
                    return fail("tick interval must be between 0 and 3600 seconds");
                event.type = EventType::Tick;
            } else
            {
                return fail("unknown event or wrong number of event settings");
            }

            /**
             * @brief Handles push_back for this part of Duke3D.
             * @return The push_back value.
             */
            events_.push_back(std::move(event));
            currentEvent = &events_.back();
            /**
             * @brief Handles clear for this part of Duke3D.
             * @return The clear value.
             */
            conditionals.clear();
            continue;
        }

        if (!currentEvent) return fail("command must be inside an event");
        if (command == "end")
        {
            if (tokens.size() != 1) return fail("end does not take settings");
            if (!conditionals.empty()) return fail("if block is missing endif");
            currentEvent = nullptr;
            continue;
        }
        if (currentEvent->instructions.size() >= MaximumInstructionsPerEvent)
            return fail("event contains too many commands");

        Instruction instruction;
        if (command == "message" && tokens.size() == 2)
        {
            if (tokens[1].size() > MaximumMessageLength)
                return fail("message is too long");
            instruction.operation = Operation::Message;
            instruction.text = tokens[1];
        /**
         * @brief Handles if for this part of Duke3D.
         * @param command The command value used by this operation.
         * @return The if value.
         */
        } else if (command == "give" && tokens.size() == 3)
        {
            const std::string type = Lowercase(tokens[1]);
            if (type == "health" || type == "armor")
            {
                if (!ParseNumber(tokens[2], instruction.first) || instruction.first < 0 || instruction.first > 1000)
                    return fail("health or armor amount is invalid");
                instruction.operation = type == "health" ? Operation::GiveHealth : Operation::GiveArmor;
            /**
             * @brief Handles if for this part of Duke3D.
             * @param type Damage or event type to apply.
             * @return The if value.
             */
            } else if (type == "weapon")
            {
                if (!ParseWeapon(tokens[2], instruction.weapon))
                    return fail("unknown weapon name");
                instruction.operation = Operation::GiveWeapon;
            } else
            {
                return fail("use give health, give armor or give weapon");
            }
        /**
         * @brief Handles if for this part of Duke3D.
         * @param command The command value used by this operation.
         * @return The if value.
         */
        } else if (command == "give" && tokens.size() == 4)
        {
            const std::string type = Lowercase(tokens[1]);
            if (type == "ammo")
            {
                if (!ParseAmmo(tokens[2], instruction.ammo) ||
                    /**
                     * @brief Handles parse number for this part of Duke3D.
                     * @param tokens The tokens value used by this operation.
                     * @param first The first value used by this operation.
                     * @return The parse number value.
                     */
                    !ParseNumber(tokens[3], instruction.first) ||
                    instruction.first < 0 || instruction.first > 999)
                    return fail("ammunition type or amount is invalid");
                instruction.operation = Operation::GiveAmmo;
            /**
             * @brief Handles if for this part of Duke3D.
             * @param type Damage or event type to apply.
             * @return The if value.
             */
            } else if (type == "inventory")
            {
                if (!ParseInventoryItem(tokens[2], instruction.inventoryItem) ||
                    /**
                     * @brief Handles parse number for this part of Duke3D.
                     * @param tokens The tokens value used by this operation.
                     * @param first The first value used by this operation.
                     * @return The parse number value.
                     */
                    !ParseNumber(tokens[3], instruction.first) ||
                    instruction.first < 0 || instruction.first > 99)
                    return fail("inventory item or amount is invalid");
                instruction.operation = Operation::GiveInventory;
            } else
            {
                return fail("use give ammo or give inventory");
            }
        /**
         * @brief Handles if for this part of Duke3D.
         * @param command The command value used by this operation.
         * @return The if value.
         */
        } else if ((command == "set" || command == "add") && tokens.size() == 3)
        {
            const std::string name = Lowercase(tokens[1]);
            if (!IsName(name) || !ParseNumber(tokens[2], instruction.first))
                return fail("variable name or number is invalid");
            instruction.operation = command == "set" ? Operation::Set : Operation::Add;
            instruction.text = name;
        /**
         * @brief Handles if for this part of Duke3D.
         * @param command The command value used by this operation.
         * @return The if value.
         */
        } else if (command == "if_eq" && tokens.size() == 3)
        {
            const std::string name = Lowercase(tokens[1]);
            if (!IsName(name) || !ParseNumber(tokens[2], instruction.first))
                return fail("if_eq needs a variable name and a number");
            if (conditionals.size() >= MaximumConditionalDepth)
                return fail("too many nested if blocks");
            instruction.operation = Operation::IfEqual;
            instruction.text = name;
            /**
             * @brief Handles push_back for this part of Duke3D.
             * @return The push_back value.
             */
            conditionals.push_back({ currentEvent->instructions.size(), std::numeric_limits<std::size_t>::max() });
        /**
         * @brief Handles if for this part of Duke3D.
         * @param command The command value used by this operation.
         * @return The if value.
         */
        } else if (command == "else" && tokens.size() == 1)
        {
            if (conditionals.empty()) return fail("else has no matching if_eq");
            Conditional &conditional = conditionals.back();
            if (conditional.elseIndex != std::numeric_limits<std::size_t>::max())
                return fail("if block has more than one else");
            instruction.operation = Operation::Jump;
            conditional.elseIndex = currentEvent->instructions.size();
            currentEvent->instructions[conditional.ifIndex].jumpTarget = conditional.elseIndex + 1;
        /**
         * @brief Handles if for this part of Duke3D.
         * @param command The command value used by this operation.
         * @return The if value.
         */
        } else if (command == "endif" && tokens.size() == 1)
        {
            if (conditionals.empty()) return fail("endif has no matching if_eq");
            const Conditional conditional = conditionals.back();
            /**
             * @brief Handles pop_back for this part of Duke3D.
             * @return The pop_back value.
             */
            conditionals.pop_back();
            const std::size_t afterEnd = currentEvent->instructions.size();
            if (conditional.elseIndex == std::numeric_limits<std::size_t>::max())
                currentEvent->instructions[conditional.ifIndex].jumpTarget = afterEnd;
            else
                currentEvent->instructions[conditional.elseIndex].jumpTarget = afterEnd;
            continue;
        /**
         * @brief Handles if for this part of Duke3D.
         * @param command The command value used by this operation.
         * @return The if value.
         */
        } else if (command == "activate" && tokens.size() == 3)
        {
            if (!ParseNumber(tokens[1], instruction.first) ||
                /**
                 * @brief Handles parse number for this part of Duke3D.
                 * @param tokens The tokens value used by this operation.
                 * @param second The second value used by this operation.
                 * @return The parse number value.
                 */
                !ParseNumber(tokens[2], instruction.second) ||
                instruction.first < INT16_MIN || instruction.first > INT16_MAX ||
                instruction.second < INT16_MIN || instruction.second > INT16_MAX)
                return fail("activate needs valid lotag and hitag values");
            instruction.operation = Operation::Activate;
        } else
        {
            return fail("unknown command or wrong number of settings: " + command);
        }

        /**
         * @brief Handles push_back for this part of Duke3D.
         * @return The push_back value.
         */
        currentEvent->instructions.push_back(std::move(instruction));
    }

    if (currentEvent) return fail("event is missing end");
    return true;
}

void Duke3DScriptRuntime::RunMatching(EventType type)
{
    for (Event &event : events_)
        if (event.type == type) RunEvent(event);
}

bool Duke3DScriptRuntime::RunUseEvents(std::int16_t lotag, std::int16_t hitag)
{
    bool handled = false;
    for (Event &event : events_)
    {
        if (event.type != EventType::Use || event.lotag != lotag ||
            (event.hitag != -1 && event.hitag != hitag))
            continue;
        /**
         * @brief Handles run event for this part of Duke3D.
         * @param event Input event received from the host.
         * @return The run event value.
         */
        RunEvent(event);
        handled = true;
    }
    return handled;
}

bool Duke3DScriptRuntime::RunEvent(Event &event)
{
    std::size_t instructionIndex = 0;
    std::size_t steps = 0;
    while (instructionIndex < event.instructions.size() && steps < MaximumInstructionSteps)
    {
        const Instruction &instruction = event.instructions[instructionIndex];
        ++steps;

        if (instruction.operation == Operation::IfEqual)
        {
            const auto variable = variables_.find(instruction.text);
            const std::int32_t value = variable == variables_.end() ? 0 : variable->second;
            instructionIndex = value == instruction.first
                ? instructionIndex + 1 : instruction.jumpTarget;
            continue;
        }
        if (instruction.operation == Operation::Jump)
        {
            instructionIndex = instruction.jumpTarget;
            continue;
        }

        /**
         * @brief Handles execute for this part of Duke3D.
         * @param instruction The instruction value used by this operation.
         * @return The execute value.
         */
        Execute(instruction);
        ++instructionIndex;
    }

    return steps < MaximumInstructionSteps || instructionIndex >= event.instructions.size();
}

bool Duke3DScriptRuntime::Execute(const Instruction &instruction)
{
    if (!player_) return false;

    Duke3DPlayerState &state = player_->GetMutableState();
    switch (instruction.operation)
    {
    case Operation::Message:
        message_ = instruction.text;
        return true;
    case Operation::GiveHealth:
        /**
         * @brief Restores the requested amount of health.
         * @param first The first value used by this operation.
         * @return The heal value.
         */
        player_->Heal(instruction.first);
        return true;
    case Operation::GiveArmor:
        /**
         * @brief Handles add armor for this part of Duke3D.
         * @param first The first value used by this operation.
         * @return The add armor value.
         */
        state.AddArmor(instruction.first);
        return true;
    case Operation::GiveAmmo:
        /**
         * @brief Handles add ammo for this part of Duke3D.
         * @param ammo Ammunition count to read or change.
         * @param first The first value used by this operation.
         * @return The add ammo value.
         */
        state.AddAmmo(instruction.ammo, instruction.first);
        return true;
    case Operation::GiveWeapon:
        /**
         * @brief Handles unlock weapon for this part of Duke3D.
         * @param weapon Weapon to use or update.
         * @return The unlock weapon value.
         */
        state.UnlockWeapon(instruction.weapon);
        return true;
    case Operation::GiveInventory:
        /**
         * @brief Handles add inventory for this part of Duke3D.
         * @param inventoryItem The inventory item value used by this operation.
         * @param first The first value used by this operation.
         * @return The add inventory value.
         */
        state.AddInventory(instruction.inventoryItem, instruction.first);
        return true;
    case Operation::Set:
        if (variables_.find(instruction.text) == variables_.end() &&
            /**
             * @brief Handles size for this part of Duke3D.
             * @return The size value.
             */
            variables_.size() >= MaximumVariables)
            return false;
        variables_[instruction.text] = instruction.first;
        return true;
    case Operation::Add:
    {
        if (variables_.find(instruction.text) == variables_.end() &&
            /**
             * @brief Handles size for this part of Duke3D.
             * @return The size value.
             */
            variables_.size() >= MaximumVariables)
            return false;
        std::int32_t &value = variables_[instruction.text];
        const std::int64_t result = static_cast<std::int64_t>(value) + instruction.first;
        value = static_cast<std::int32_t>(std::clamp<std::int64_t>(
            result, INT32_MIN, INT32_MAX));
        return true;
    }
    case Operation::Activate:
        return interactions_ && interactions_->ActivateByTag(
            static_cast<std::int16_t>(instruction.first),
            static_cast<std::int16_t>(instruction.second));
    case Operation::IfEqual:
    case Operation::Jump:
        break;
    }
    return false;
}
