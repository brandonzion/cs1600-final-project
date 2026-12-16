#ifndef UART_CAN_H
#define UART_CAN_H

#include <Arduino.h>
#include <stdint.h>
#include "../can_frame.h"

const uint8_t UART_START_BYTE = 0xAA; // tells us new packet started
// start byte + CAN ID (4 bytes) + flags (1 byte) + DLC (1 byte) + data (8 bytes) + checksum (1 byte)
const uint8_t UART_MAX_PACKET_SIZE = 16;

// serializes and deserializes CAN frames over a UART Stream with XOR checksum verification.
class UARTCAN {
public:
    // binds UARTCAN to a serial port.
    // in: port | out: none | side effects: sets serial reference.
    explicit UARTCAN(Stream &port);

    // validates, serializes, and transmits a CAN data frame over UART.
    // in: frame | out: true if all bytes written | side effects: writes 8-16 bytes to serial.
    bool send(const CANFrame &frame);

    // reads serial bytes, verifies checksum, and unpacks a CAN data frame.
    // in: frame (output ref) | out: true if valid frame decoded | side effects: drains serial, mutates rx buffer/state.
    bool receive(CANFrame &frame);

    // resets packet parser state.
    // in: none | out: none | side effects: zeros index and expectedLength.
    void resetReceiver();

    // computes 8-bit XOR checksum over a byte buffer.
    // in: data, length | out: checksum byte | side effects: none.
    uint8_t calculateChecksum(const uint8_t *data, uint8_t length) const;

private:
    Stream &serial; // byte flow
    // receive parser state
    uint8_t buf[UART_MAX_PACKET_SIZE] = {}; // buffer holds incoming bytes til full packet received
    uint8_t index = 0;
    uint8_t expectedLength = 0;
};

#endif