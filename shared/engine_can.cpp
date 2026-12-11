#include "engine_can.h"

// packs EngineState (RPM and gear) into a standard CANFrame.
// in: engine | out: populated CANFrame | side effects: none.
CANFrame encodeEngineState(const EngineState &engine) {
    CANFrame frame = {};
    frame.id = CAN_ID_ENGINE_STATE;
    frame.extended = false;
    frame.dlc = ENGINE_STATE_MAX_PAYLOAD;

    // RPM, big-endian 2 bytes
    frame.data[0] = (engine.rpm >> 8);
    frame.data[1] = engine.rpm & 0xFF;
    // gear, 1 byte
    frame.data[2] = engine.gear;
    return frame;
}

// validates and unpacks a CANFrame into an EngineState struct.
// in: frame, engine (output ref) | out: true if ID and DLC match, false otherwise | side effects: updates engine on success.
bool decodeEngineState(const CANFrame &frame, EngineState &engine) {
    if (frame.id != CAN_ID_ENGINE_STATE || frame.dlc != ENGINE_STATE_MAX_PAYLOAD) {
        return false;
    }
    engine.rpm = ((uint16_t)frame.data[0] << 8) | frame.data[1];
    engine.gear = frame.data[2];
    return true;
}