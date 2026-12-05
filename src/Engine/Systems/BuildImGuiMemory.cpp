#include "BuildImGuiMemory.h"

#include <cstdlib>

void *BuildImGuiAllocate(std::size_t size, void *userData)
{
    (void)userData;
    return std::malloc(size);
}

void BuildImGuiFree(void *memory, void *userData)
{
    (void)userData;
    std::free(memory);
}
