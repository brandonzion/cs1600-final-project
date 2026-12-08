#ifndef UART_CAN_H
#define UART_CAN_H

#include <Arduino.h>
#include <cstdint>
#include "../can_frame.h"

const uint8_t UART_START_BYTE = 0xAA; // tells us new packet started
// start byte + CAN ID (4 bytes) + flags (1 byte) + DLC (1 byte) + data (8 bytes) + checksum (1 byte)
const uint8_t UART_MAX_PACKET_SIZE = 16; 

// goal of this class is to implement a UART to CAN bridge that can send and receive CAN frames over a serial connection. 
// handles serialization and deserialization of CAN frames + calculation of checksums for data integrity.
// UART = transport layer, CAN = protocol layer. 

// NEED TO TEST: DLC = 0, DLC = 8, invalid standard CAN IDs, invalid extended CAN IDs, and corrupted checksums
class UARTCAN {

private:
    Stream &serial; // byte flow
    // receive parser state
    uint8_t buf[UART_MAX_PACKET_SIZE] = {}; // buffer holds incoming bytes til full packet received
    uint8_t index = 0;
    uint8_t expectedLength = 0;
    
    uint8_t calculateChecksum(const uint8_t *data, uint8_t length) const;
    void resetReceiver();

// includes send, recieve, and constructor
public:
    UARTCAN(Stream &port);

    // send and serialize
    bool send(const CANFrame &frame); 

    // receive and deserialize
    bool receive(CANFrame &frame);
};

#endif
