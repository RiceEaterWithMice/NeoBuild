/**
 * @file Duke3DSaveSlots.h
 * @brief Lists and manages the save-game slots.
 */
#pragma once

#include <cstdint>
#include <string>

/**
 * @brief Lists and manages the save-game slots.
 */
class Duke3DSaveSlots final
{
public:
    static constexpr std::uint32_t SlotCount = 8;

    // Slots use fixed names so console input can never turn into a file path.
    /**
     * @brief Returns the current path.
     * @param slot Save-game slot to load or update.
     * @param path File path used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    static bool GetPath(std::uint32_t slot, std::string &path);
};
