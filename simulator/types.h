#pragma once
#include <stdint.h>

// Shift request: no change, increase gear, or decrease gear.
enum class GearShift : uint8_t { NONE, UPSHIFT, DOWNSHIFT };
