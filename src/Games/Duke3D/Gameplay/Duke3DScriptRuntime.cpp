/**
 * @file Duke3DScriptRuntime.cpp
 * @brief Parses Duke3D game definitions and runs their map events, conditions, variables and actions.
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

namespace
{
constexpr std::size_t MaximumEvents = 128;
constexpr std::size_t MaximumInstructionsPerEvent = 256;
constexpr std::size_t MaximumInstructionSteps = 256;
constexpr std::size_t MaximumVariables = 64;
constexpr std::size_t MaximumConditionalDepth = 16;
constexpr std::size_t MaximumMessageLength = 160;

std::string Lowercase(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c)
    {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

bool ParseNumber(const std::string &text, std::int32_t &value)
{
    return Duke3DParseInteger(text, value);
}

bool ParsePositiveDouble(const std::string &text, double &value)
{
    try
    {
        std::size_t used = 0;
        value = std::stod(text, &used);
        return used == text.size() && std::isfinite(value) && value > 0.0;

    } catch (...)
    {
        return false;
    }
}

bool IsName(const std::string &value)
{
    if (value.empty() || value.size() > 32) return false;
    return std::all_of(value.begin(), value.end(), [](unsigned char c)
    {
        return std::isalnum(c) || c == '_';
    });
}

bool ParseAmmo(const std::string &name, Duke3DAmmo &ammo)
{
    const std::string value = Lowercase(name);
    if (value == "bullets") ammo = Duke3DAmmo::Bullets;

    else if (value == "shells") ammo = Duke3DAmmo::Shells;

    else if (value == "rockets") ammo = Duke3DAmmo::Rockets;

    else if (value == "pipebombs") ammo = Duke3DAmmo::PipeBombs;

    else if (value == "shrinker") ammo = Duke3DAmmo::ShrinkerCells;

    else if (value == "devastator") ammo = Duke3DAmmo::DevastatorRounds;

    else if (value == "tripmines") ammo = Duke3DAmmo::TripMines;

    else if (value == "freezer") ammo = Duke3DAmmo::FreezerCells;

    else if (value == "expander") ammo = Duke3DAmmo::ExpanderCells;
    else return false;
    return true;
}

bool ParseInventoryItem(const std::string &name, Duke3DInventoryItem &item)
{
    const std::string value = Lowercase(name);
    if (value == "medkit") item = Duke3DInventoryItem::Medkit;

    else if (value == "steroids") item = Duke3DInventoryItem::Steroids;

    else if (value == "jetpack") item = Duke3DInventoryItem::Jetpack;
    else return false;
    return true;
}

bool ParseWeapon(const std::string &name, Duke3DWeapon &weapon)
{
    const std::string value = Lowercase(name);
    if (value == "kick") weapon = Duke3DWeapon::Kick;

    else if (value == "pistol") weapon = Duke3DWeapon::Pistol;

    else if (value == "shotgun") weapon = Duke3DWeapon::Shotgun;

    else if (value == "chaingun") weapon = Duke3DWeapon::Chaingun;

    else if (value == "rpg") weapon = Duke3DWeapon::RPG;

    else if (value == "pipebomb") weapon = Duke3DWeapon::PipeBomb;

    else if (value == "shrinker") weapon = Duke3DWeapon::Shrinker;

    else if (value == "devastator") weapon = Duke3DWeapon::Devastator;

    else if (value == "tripmine") weapon = Duke3DWeapon::TripMine;

    else if (value == "freezer") weapon = Duke3DWeapon::FreezeRay;

    else if (value == "expander") weapon = Duke3DWeapon::Expander;
    else return false;
    return true;
}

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

                tokens.push_back(token);

                token.clear();
                tokenStarted = false;
            }
            continue;
        }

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

    events_.clear();

    variables_.clear();

    message_.clear();

    std::string source;
    if (!Duke3DReadTextFile(imports, "DUKE3D.SCRIPT", source))
        return true;

    std::string error;
    if (!Parse(source, &error))
    {
        std::cerr << "Duke3D script: " << error << '\n';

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

    events_.clear();

    variables_.clear();

    message_.clear();
    return Parse(source, error);
}

void Duke3DScriptRuntime::Shutdown() noexcept
{
    imports_ = nullptr;
    player_ = nullptr;
    interactions_ = nullptr;

    events_.clear();

    variables_.clear();

    message_.clear();
}

void Duke3DScriptRuntime::TriggerMapStart()
{

    RunMatching(EventType::MapStart);
}

bool Duke3DScriptRuntime::TriggerUse(std::int16_t lotag, std::int16_t hitag)
{
    return RunUseEvents(lotag, hitag);
}

void Duke3DScriptRuntime::TriggerActorKilled()
{

    RunMatching(EventType::ActorKilled);
}

void Duke3DScriptRuntime::TriggerPickupCollected()
{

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

            RunEvent(event);
            ++runs;
        }
    }
}

const std::string &Duke3DScriptRuntime::GetMessage() const noexcept
{
    return message_;
}

void Duke3DScriptRuntime::SetMessage(std::string message)
{
    if (message.size() > MaximumMessageLength) message.resize(MaximumMessageLength);
    message_ = std::move(message);
}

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

    events_.clear();
    if (source.size() > 1024u * 1024u)
    {
        if (error) *error = "script is larger than the 1 MiB limit";
        return false;
    }

    std::istringstream input(source);
    std::string line;
    Event *currentEvent = nullptr;
    std::size_t lineNumber = 0;


    struct Conditional
    {
        std::size_t ifIndex = 0;
        std::size_t elseIndex = std::numeric_limits<std::size_t>::max();
    };
    std::vector<Conditional> conditionals;

    const auto fail = [this, error, &lineNumber](const std::string &reason)
    {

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

            else if (name == "actor_killed" && tokens.size() == 2)
                event.type = EventType::ActorKilled;

            else if (name == "pickup_collected" && tokens.size() == 2)
                event.type = EventType::PickupCollected;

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

            } else if (name == "tick" && tokens.size() == 3)
            {
                if (!ParsePositiveDouble(tokens[2], event.interval) || event.interval > 3600.0)
                    return fail("tick interval must be between 0 and 3600 seconds");
                event.type = EventType::Tick;
            } else
            {
                return fail("unknown event or wrong number of event settings");
            }


            events_.push_back(std::move(event));
            currentEvent = &events_.back();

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

        } else if (command == "give" && tokens.size() == 3)
        {
            const std::string type = Lowercase(tokens[1]);
            if (type == "health" || type == "armor")
            {
                if (!ParseNumber(tokens[2], instruction.first) || instruction.first < 0 || instruction.first > 1000)
                    return fail("health or armor amount is invalid");
                instruction.operation = type == "health" ? Operation::GiveHealth : Operation::GiveArmor;

            } else if (type == "weapon")
            {
                if (!ParseWeapon(tokens[2], instruction.weapon))
                    return fail("unknown weapon name");
                instruction.operation = Operation::GiveWeapon;
            } else
            {
                return fail("use give health, give armor or give weapon");
            }

        } else if (command == "give" && tokens.size() == 4)
        {
            const std::string type = Lowercase(tokens[1]);
            if (type == "ammo")
            {
                if (!ParseAmmo(tokens[2], instruction.ammo) ||

                    !ParseNumber(tokens[3], instruction.first) ||
                    instruction.first < 0 || instruction.first > 999)
                    return fail("ammunition type or amount is invalid");
                instruction.operation = Operation::GiveAmmo;

            } else if (type == "inventory")
            {
                if (!ParseInventoryItem(tokens[2], instruction.inventoryItem) ||

                    !ParseNumber(tokens[3], instruction.first) ||
                    instruction.first < 0 || instruction.first > 99)
                    return fail("inventory item or amount is invalid");
                instruction.operation = Operation::GiveInventory;
            } else
            {
                return fail("use give ammo or give inventory");
            }

        } else if ((command == "set" || command == "add") && tokens.size() == 3)
        {
            const std::string name = Lowercase(tokens[1]);
            if (!IsName(name) || !ParseNumber(tokens[2], instruction.first))
                return fail("variable name or number is invalid");
            instruction.operation = command == "set" ? Operation::Set : Operation::Add;
            instruction.text = name;

        } else if (command == "if_eq" && tokens.size() == 3)
        {
            const std::string name = Lowercase(tokens[1]);
            if (!IsName(name) || !ParseNumber(tokens[2], instruction.first))
                return fail("if_eq needs a variable name and a number");
            if (conditionals.size() >= MaximumConditionalDepth)
                return fail("too many nested if blocks");
            instruction.operation = Operation::IfEqual;
            instruction.text = name;

            conditionals.push_back({ currentEvent->instructions.size(), std::numeric_limits<std::size_t>::max() });

        } else if (command == "else" && tokens.size() == 1)
        {
            if (conditionals.empty()) return fail("else has no matching if_eq");
            Conditional &conditional = conditionals.back();
            if (conditional.elseIndex != std::numeric_limits<std::size_t>::max())
                return fail("if block has more than one else");
            instruction.operation = Operation::Jump;
            conditional.elseIndex = currentEvent->instructions.size();
            currentEvent->instructions[conditional.ifIndex].jumpTarget = conditional.elseIndex + 1;

        } else if (command == "endif" && tokens.size() == 1)
        {
            if (conditionals.empty()) return fail("endif has no matching if_eq");
            const Conditional conditional = conditionals.back();

            conditionals.pop_back();
            const std::size_t afterEnd = currentEvent->instructions.size();
            if (conditional.elseIndex == std::numeric_limits<std::size_t>::max())
                currentEvent->instructions[conditional.ifIndex].jumpTarget = afterEnd;
            else
                currentEvent->instructions[conditional.elseIndex].jumpTarget = afterEnd;
            continue;

        } else if (command == "activate" && tokens.size() == 3)
        {
            if (!ParseNumber(tokens[1], instruction.first) ||

                !ParseNumber(tokens[2], instruction.second) ||
                instruction.first < INT16_MIN || instruction.first > INT16_MAX ||
                instruction.second < INT16_MIN || instruction.second > INT16_MAX)
                return fail("activate needs valid lotag and hitag values");
            instruction.operation = Operation::Activate;
        } else
        {
            return fail("unknown command or wrong number of settings: " + command);
        }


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

        player_->Heal(instruction.first);
        return true;
    case Operation::GiveArmor:

        state.AddArmor(instruction.first);
        return true;
    case Operation::GiveAmmo:

        state.AddAmmo(instruction.ammo, instruction.first);
        return true;
    case Operation::GiveWeapon:

        state.UnlockWeapon(instruction.weapon);
        return true;
    case Operation::GiveInventory:

        state.AddInventory(instruction.inventoryItem, instruction.first);
        return true;
    case Operation::Set:
        if (variables_.find(instruction.text) == variables_.end() &&

            variables_.size() >= MaximumVariables)
            return false;
        variables_[instruction.text] = instruction.first;
        return true;
    case Operation::Add:
    {
        if (variables_.find(instruction.text) == variables_.end() &&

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
