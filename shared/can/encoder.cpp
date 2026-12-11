#include "encoder.h"

#include "crc.h"
#include "stuffing.h"

// helper for stuffing.
// appends a single bit (0 or 1) to the buffer. 
// returns false if the buffer is full or bit is not 0 or 1.
bool addBit(CANBitBuffer* buffer, uint8_t bit) {
    if (buffer == nullptr || buffer->length >= MAX_FRAME_BITS || bit > 1) {
        return false;
    }
    buffer->bits[buffer->length++] = bit;
    return true;
}

// helper for forming frames. 
// appends a full field to the buffer (ex. a 4-bit DLC field).
// returns false if width is invalid or the buffer overflows.
bool addField(CANBitBuffer* buffer, uint32_t value, uint8_t width) {
    if (buffer == nullptr || width > 32) {
        return false;
    }
    // subtract from loop b/c want to add MSB-first
    for (uint8_t i = width; i > 0; --i) {
        uint8_t bit = value >> (i - 1) & 1;
        if (!addBit(buffer, bit)) {
            return false;
        }
    }
    return true;
}

// TODO DOWN
// build the destuffed bitstream from SOF to CRC. 
bool buildDestuffedBits(const CANFrame& frame, CANBitBuffer* output) {
    if (output == nullptr || !frameValid(frame)) {
        return false;
    }
    CANBitBuffer build = {};
    uint8_t rtr = 0;
    if (frame.type == CANFrameType::Remote) {
        rtr = 1;
    }
    // SOF = dominant (0)
    if (!addBit(&build, 0)) {
        return false;
    }
    if (frame.extended) {
        // ID 28-18 (11), SRR (1), IDE (1), ID 17-0 (18), RTR (1), r1 (0), r0 (0), DLC (4)
        const uint32_t std_id = (frame.id >> 18) & 0x7FFUL; // 0b 0111 1111 1111 
        const uint32_t ext_id = frame.id & 0x3FFFFUL; // 0b 0011 1111 1111 1111 1111

        if (!addField(&build, std_id, 11)) return false;
        if (!addBit(&build, 1)) return false; // SRR: recessive
        if (!addBit(&build, 1)) return false; // IDE: extended frame
        if (!addField(&build, ext_id, 18)) return false;
        if (!addBit(&build, rtr)) return false;
        if (!addBit(&build, 0)) return false; // r1: dominant
        if (!addBit(&build, 0)) return false; // r0: dominant
    } else {
        // 11-bit ID (11), RTR (1), IDE (0), r0 (0), DLC (4)
        const uint32_t std_id = frame.id & 0x7FFUL; // 0b 0111 1111 1111 

        if (!addField(&build, std_id, 11)) return false;
        if (!addBit(&build, rtr)) return false;
        if (!addBit(&build, 0)) return false; // IDE: standard frame
        if (!addBit(&build, 0)) return false; // r0: dominant
    }

    if (!addField(&build, frame.dlc, 4)) {
        return false;
    }

    // remote frames carry no data field even when DLC is nonzero.
    if (frame.type == CANFrameType::Data) {
        for (uint8_t i = 0; i < frame.dlc; ++i) {
            if (!addField(&build, frame.data[i], 8)) {
                return false;
            }
        }
    }

    // calculate and append 15-bit CRC over SOF through data field.
    uint16_t crc = 0;
    if (!CRC(build.bits, build.length, &crc)) {
        return false;
    }
    if (!addField(&build, crc, 15)) {
        return false;
    }

    *output = build;
    return true;
}

// encodes a logical CANFrame into a complete wire-ready bit stream through EOF.
// applies bit-stuffing from SOF through CRC, then appends unstuffed trailer bits.
bool buildStuffedBits(const CANFrame& frame, CANBitBuffer* output) {
    if (output == nullptr) {
        return false;
    }

    CANBitBuffer raw = {};
    if (!buildDestuffedBits(frame, &raw)) {
        return false;
    }

    CANBitBuffer build = {};
    if (!stuffBits(raw.bits, raw.length, &build)) {
        return false;
    }

    // unstuffed trailer fields: CRC delimiter (1), ACK slot (1), ACK delimiter (1), EOF (7).
    // intermission (3 bits) is excluded and handled by the controller between frames.
    if (!addBit(&build, 1)) return false; // CRC delimiter
    if (!addBit(&build, 1)) return false; // ACK slot (transmitter releases bus)
    if (!addBit(&build, 1)) return false; // ACK delimiter

    for (uint8_t i = 0; i < 7; ++i) {
        if (!addBit(&build, 1)) return false; // EOF
    }

    *output = build;
    return true;
}