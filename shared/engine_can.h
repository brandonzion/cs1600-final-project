#ifndef ENGINE_CAN_H
#define ENGINE_CAN_H

#include <cstdint>
#include "can_frame.h"
#include "engine_state.h"

// max engine state payload size
const uint8_t ENGINE_STATE_MAX_PAYLOAD = 3;
// every CAN packet has IDs that sort them into categories
const uint32_t CAN_ID_ENGINE_STATE = 0x100;

// encode engine state to CAN frame
CANFrame encodeEngineState(const EngineState &engine);

// decode CAN frame to engine state
bool decodeEngineState(const CANFrame &frame, EngineState &engine);

#endif 
