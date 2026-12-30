#pragma once
// Blocks of data that survive power off (flash). Does not know what is in them.
#include <stdint.h>

namespace storage {

constexpr int BLOCKS = 5;

// false = nothing valid stored. If less was stored than size, the rest of data stays untouched.
bool load(int block, void *data, unsigned size);
void save(int block, const void *data, unsigned size);  // stops this core for about 50 ms, at most 244 bytes

}  // namespace storage
