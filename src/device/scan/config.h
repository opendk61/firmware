#pragma once
// Only values, no logic.
#include <stdint.h>

namespace device::scan {

#ifndef DK61_STEP_US  // a test may set another one
#define DK61_STEP_US 16
#endif
constexpr uint32_t STEP_US = DK61_STEP_US;  // 8 steps read the whole keyboard

}  // namespace device::scan
