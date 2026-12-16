#ifndef CAN_FRAME_H
#define CAN_FRAME_H

#include <stdint.h>

// max CAN payload size
const uint8_t CAN_MAX_PAYLOAD = 8;
// can id max value for extended frame is 29 bits
const uint32_t EXTENDED_ID_MAX = 0x1FFFFFFFUL;
// can id max value for standard frame is 11 bits
const uint32_t STANDARD_ID_MAX = 0x7FFUL;

// defined in spec (3.49): data frames transmit data and 
// remote frames "request the transmission of a dedicated data frame."
// this doesn't matter for the group's final project, just johanna's capstone
enum class CANFrameType : uint8_t {
    Data,
    Remote
};

// logical CAN frame
// shared with both UART bitstream transport and custom CAN encoding/decoding. 
struct CANFrame {
    uint32_t id; // 11-bit (standard) or 29-bit (extended) identifier
    uint8_t extended; // 1 if extended frame, 0 if standard frame
    uint8_t dlc; // 4-bit data length code from 0-8, representing how many (0-8) bytes of payload data
    uint8_t data[CAN_MAX_PAYLOAD]; // payload

    CANFrameType type; // data or remote frame
};

// validates a CANFrame's extended flag, identifier range, DLC length, and frame type.
// in: frame | out: true if valid, false otherwise | side effects: none.
bool frameValid(const CANFrame& frame);

#endif