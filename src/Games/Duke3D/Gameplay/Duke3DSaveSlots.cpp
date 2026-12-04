/**
 * @file Duke3DSaveSlots.cpp
 * @brief Builds the save-slot file names and paths used by the Duke3D save menu.
 */
#include "Duke3DSaveSlots.h"

bool Duke3DSaveSlots::GetPath(std::uint32_t slot, std::string &path)
{
    if (slot == 0 || slot > SlotCount) return false;

    const char tens = static_cast<char>('0' + slot / 10);
    const char ones = static_cast<char>('0' + slot % 10);
    path = "Saves/SLOT";
    if (tens != '0') path.push_back(tens);

    path.push_back(ones);
    path += ".SAV";
    return true;
}
