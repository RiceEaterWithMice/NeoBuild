#pragma once

#include <cstddef>

void *BuildImGuiAllocate(std::size_t size, void *userData);
void BuildImGuiFree(void *memory, void *userData);
