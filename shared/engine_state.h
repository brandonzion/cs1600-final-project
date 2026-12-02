#pragma once
#include <stdint.h>

// engine state CAN frame.
struct EngineState {
  uint16_t rpm;
  uint8_t  gear;
};
