#pragma once

#include <Core/BuildWorld.h>

#include <cstdint>
#include <vector>

class Duke3DParentalLockSystem final
{
public:
    void Apply(BuildWorld &world, bool locked) noexcept;
    void Reset() noexcept;

private:
    std::vector<std::int16_t> originalWallTextures_;
};
