#include "decoder.h"

#include "crc.h"
#include "stuffing.h"

uint32_t readField(const uint8_t* bits, size_t start, uint8_t width) {
    uint32_t value = 0;
    for (uint8_t i = 0; i < width; ++i) value = (value << 1) | bits[start + i];
    return value;
}

bool decodeBitsToFrame(const uint8_t* bits, size_t bit_count, CANFrame* output) {
    if (bits == nullptr || output == nullptr || bit_count < 1 + FRAME_TRAILER_BITS || bits[0] != 0) {
        return false;
    } 
    // IDE @ bit 13 in both standard and extended
    CANBitBuffer prefix = {};
    size_t prefix_consumed = 0;
    if (!destuffBits(bits, bit_count, 14, &prefix, &prefix_consumed)) return false;
    const bool extended = prefix.bits[13] == 1;
    const size_t header_length = extended ? 39 : 19;

    CANBitBuffer header = {};
    size_t ignored = 0;
    if (!destuffBits(bits, bit_count, header_length, &header, &ignored)) return false;

    CANFrame decoded = {};
    decoded.extended = extended ? 1 : 0;
    uint8_t dlc = 0;

    if (extended) {
        // SOF, base ID, SRR, IDE, extension, RTR, r1, r0, DLC.
        if (header.bits[12] != 1 || header.bits[33] != 0 || header.bits[34] != 0) return false;
        decoded.id = (readField(header.bits, 1, 11) << 18) | readField(header.bits, 14, 18);
        decoded.type = header.bits[32] == 0 ? CANFrameType::Data : CANFrameType::Remote;
        dlc = static_cast<uint8_t>(readField(header.bits, 35, 4));
    } else {
        // SOF, ID, RTR, IDE, r0, DLC.
        if (header.bits[14] != 0) return false;
        decoded.id = readField(header.bits, 1, 11);
        decoded.type = header.bits[12] == 0 ? CANFrameType::Data : CANFrameType::Remote;
        dlc = static_cast<uint8_t>(readField(header.bits, 15, 4));
    }

    if (dlc > CAN_MAX_PAYLOAD) return false;
    decoded.dlc = dlc;
    const size_t payload_bits = decoded.type == CANFrameType::Data ? static_cast<size_t>(dlc) * 8 : 0;
    const size_t raw_length = header_length + payload_bits + 15;
    if (raw_length > MAX_UNSTUFFED_BITS) return false;

    CANBitBuffer raw = {};
    size_t stuffed_length = 0;
    if (!destuffBits(bits, bit_count, raw_length, &raw, &stuffed_length)) return false;
    if (stuffed_length + FRAME_TRAILER_BITS != bit_count) return false;

    const size_t crc_input_length = raw_length - 15;
    const uint16_t received_crc = static_cast<uint16_t>(readField(raw.bits, crc_input_length, 15));
    uint16_t calculated_crc = 0;
    if (!CRC(raw.bits, crc_input_length, &calculated_crc) || received_crc != calculated_crc) return false;

    size_t trailer = stuffed_length;
    if (bits[trailer++] != 1) return false; // CRC delimiter
    if (bits[trailer] > 1) return false;    // ACK slot may be dominant or recessive
    ++trailer;
    if (bits[trailer++] != 1) return false; // ACK delimiter
    for (uint8_t i = 0; i < 7; ++i) if (bits[trailer++] != 1) return false;

    if (decoded.type == CANFrameType::Data) {
        for (uint8_t i = 0; i < dlc; ++i) decoded.data[i] = static_cast<uint8_t>(readField(raw.bits, header_length + i * 8, 8));
    }
    if (!frameValid(decoded)) return false;
    *output = decoded;
    return true;
}
