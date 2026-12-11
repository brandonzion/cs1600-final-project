#include <Arduino.h>
#include "uart_can.h"

// binds UARTCAN to a serial port.
// in: port | out: none | side effects: sets serial reference.
UARTCAN::UARTCAN(Stream &port) : serial(port) {}

// computes 8-bit XOR checksum over a byte buffer.
// in: data, length | out: checksum byte | side effects: none.
uint8_t UARTCAN::calculateChecksum(const uint8_t *data, uint8_t length) const {
    uint8_t checksum = 0;
    for (uint8_t i = 0; i < length; i++) {
        checksum ^= data[i];
    }
    return checksum;
}

// resets packet parser state.
// in: none | out: none | side effects: zeros index and expectedLength.
void UARTCAN::resetReceiver() {
    index = 0;
    expectedLength = 0;
}

// validates, serializes, and transmits a CAN data frame over UART.
// in: frame | out: true if all bytes written | side effects: writes 8-16 bytes to serial.
bool UARTCAN::send(const CANFrame &frame) {
    if (!frameValid(frame) || frame.type != CANFrameType::Data) {
        return false;
    }
    uint8_t packet[UART_MAX_PACKET_SIZE];
        
    // start byte + CAN ID (4 bytes) + flags (1 byte) + DLC (1 byte) + data (8 bytes) + checksum (1 byte)

    packet[0] = UART_START_BYTE;
    packet[1] = (frame.id >> 24) & 0xFF;
    packet[2] = (frame.id >> 16) & 0xFF;
    packet[3] = (frame.id >> 8) & 0xFF;
    packet[4] = frame.id & 0xFF;
    packet[5] = 0;
    if (frame.extended) {
        packet[5] = 0x01;
    } 
    else {
        packet[5] = 0x00;
    }
    packet[6] = frame.dlc;
    for (uint8_t i = 0; i < frame.dlc; i++) {
        packet[7 + i] = frame.data[i];
    }
    packet[7 + frame.dlc] = calculateChecksum(&packet[1], 6 + frame.dlc);

    // boom transmit packet
    return serial.write(packet, 8 + frame.dlc) == 8 + frame.dlc;
}

// reads serial bytes, verifies checksum, and unpacks a CAN data frame.
// in: frame (output ref) | out: true if valid frame decoded | side effects: drains serial, mutates rx buffer/state.
bool UARTCAN::receive(CANFrame &frame) {
    while (serial.available()) {
        uint8_t incoming = serial.read();
        // wait for start byte
        if (index == 0) {
            if (incoming == UART_START_BYTE) {
                buf[index++] = incoming;
            }
            continue;
        }
        if (index >= UART_MAX_PACKET_SIZE) {
            resetReceiver();
            continue;
        }

        buf[index++] = incoming;
        // DLC at byte 7, index 6 @ buffer, wait til index is past 6 to ensure its fully received 
        // determines how big payload is, so use this to calc expected length of packet
        if (index == 7) {
            uint8_t dlc = buf[6];
            if (dlc > CAN_MAX_PAYLOAD) {
                resetReceiver();
                continue;
            }
            expectedLength = 8 + dlc;
        }
        if (expectedLength != 0 && index == expectedLength) {
            uint8_t dlc = buf[6];
            uint8_t checksum = calculateChecksum(&buf[1], 6 + dlc);
            if (checksum != buf[7 + dlc]) {
                resetReceiver();
                continue;
            }
            // reconstruct CAN id by shifting and combining the bytes from the buffer
            uint32_t id =
                ((uint32_t)buf[1] << 24) |
                ((uint32_t)buf[2] << 16) |
                ((uint32_t)buf[3] << 8) |
                buf[4];
                
            uint8_t flags = buf[5];
            if (flags > 1) {
                resetReceiver();
                continue;
            }

            CANFrame candidate = {};
            candidate.id = id;
            candidate.extended = (flags & 0x01) != 0;
            candidate.dlc = dlc;
            candidate.type = CANFrameType::Data;

            if (!frameValid(candidate)) {
                resetReceiver();
                continue;
            }

            for (uint8_t i = 0; i < dlc; i++) {
                candidate.data[i] = buf[7 + i];
            }
            frame = candidate;
            resetReceiver();
            return true;
        }
    }
    return false;
}