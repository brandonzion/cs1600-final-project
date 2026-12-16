#ifndef ENGINE_CAN_H
#define ENGINE_CAN_H

#include <stdint.h>
#include "can_frame.h"
#include "engine_state.h"

// max engine state payload size
const uint8_t ENGINE_STATE_MAX_PAYLOAD = 3;
// every CAN packet has IDs that sort them into categories
const uint32_t CAN_ID_ENGINE_STATE = 0x100;

// packs EngineState (RPM and gear) into a standard CANFrame.
// in: engine | out: populated CANFrame | side effects: none.
CANFrame encodeEngineState(const EngineState &engine);

// validates and unpacks a CANFrame into an EngineState struct.
// in: frame, engine (output ref) | out: true if ID and DLC match, false otherwise | side effects: updates engine on success.
bool decodeEngineState(const CANFrame &frame, EngineState &engine);

#endif