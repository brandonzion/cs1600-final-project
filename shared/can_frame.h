#ifndef CAN_FRAME_H
#define CAN_FRAME_H

#include <stdint.h>
#include "engine_state.h"

// max CAN payload size
const uint8_t CAN_MAX_PAYLOAD = 8;

// logical CAN frame
// shared with both UART and custom CAN capstone 
struct CANFrame {
    uint32_t id; // 29-bit identifier
    bool extended; // boolean that defines if CANFrame uses extended identifier
    // bool remoteRequest; // RTR bit, dont think i need it but may need later
    uint8_t dlc; // 4-bit data length code from 0-8, representing how many (0-8) bytes of payload data
    uint8_t data[CAN_MAX_PAYLOAD]; // payload
};

#endif

