/**
 * @file Duke3DSaveSlots.cpp
 * @brief Lists and manages the save-game slots.
 */
#include "Duke3DSaveSlots.h"

bool Duke3DSaveSlots::GetPath(std::uint32_t slot, std::string &path)
{
    if (slot == 0 || slot > SlotCount) return false;

    const char tens = static_cast<char>('0' + slot / 10);
    const char ones = static_cast<char>('0' + slot % 10);
    path = "Saves/SLOT";
    if (tens != '0') path.push_back(tens);
    /**
     * @brief Handles push_back for this part of Duke3D.
     * @param ones The ones value used by this operation.
     * @return The push_back value.
     */
    path.push_back(ones);
    path += ".SAV";
    return true;
}
