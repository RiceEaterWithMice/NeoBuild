#pragma once

#include <cstdint>
#include <string>

class Duke3DSaveSlots final
{
public:
    static constexpr std::uint32_t SlotCount = 8;

    // Slots use fixed names so console input can never turn into a file path.
    static bool GetPath(std::uint32_t slot, std::string &path);
};
