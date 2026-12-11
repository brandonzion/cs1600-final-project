#include "transport_frame.h"
#include "bit_packing.h"

// builds a framed UART data packet containing sync bytes, header fields, and packed CAN bits.
// returns false on null pointers, invalid bit counts, or insufficient packet capacity.
bool buildDataPacket(const uint8_t* bits, size_t bit_count, uint16_t sequence, uint8_t* packet, size_t packet_capacity, size_t* packet_length) {
    if (bits == nullptr || packet == nullptr || packet_length == nullptr ||
        bit_count == 0 || bit_count > MAX_FRAME_BITS) {
        return false;
    }

    size_t payload_size = (bit_count + 7) / 8;
    size_t required_size = UART_TRANSPORT_DATA_HEADER_SIZE + payload_size;

    if (packet_capacity < required_size) {
        return false;
    }

    packet[0] = UART_BITSTREAM_SYNC_1;
    packet[1] = UART_BITSTREAM_SYNC_2;
    packet[2] = static_cast<uint8_t>(TransportMessageType::Data);
    packet[3] = (sequence >> 8) & 0xFF;
    packet[4] = sequence & 0xFF;
    packet[5] = (bit_count >> 8) & 0xFF;
    packet[6] = bit_count & 0xFF;

    size_t bytes_written = 0;
    if (!packBits(bits, bit_count, packet + UART_TRANSPORT_DATA_HEADER_SIZE, packet_capacity - UART_TRANSPORT_DATA_HEADER_SIZE, &bytes_written) ||
        bytes_written != payload_size) {
        return false;
    }

    *packet_length = required_size;
    return true;
}

// builds a framed UART ACK packet for the given sequence number.
// returns false on null pointers or insufficient packet capacity.
bool buildAckPacket(uint16_t sequence, uint8_t* packet, size_t packet_capacity, size_t* packet_length) {
    if (packet == nullptr || packet_length == nullptr ||
        packet_capacity < UART_TRANSPORT_COMMON_HEADER_SIZE) {
        return false;
    }

    packet[0] = UART_BITSTREAM_SYNC_1;
    packet[1] = UART_BITSTREAM_SYNC_2;
    packet[2] = static_cast<uint8_t>(TransportMessageType::Ack);
    packet[3] = (sequence >> 8) & 0xFF;
    packet[4] = sequence & 0xFF;

    *packet_length = UART_TRANSPORT_COMMON_HEADER_SIZE;
    return true;
}

// validates and parses a raw UART transport packet into a TransportMessage struct.
// verifies sync bytes, message type, exact packet length, zero-padded trailing bits, and bit unpacking.
bool parseTransportMessage(const uint8_t* packet, size_t packet_length, TransportMessage* message) {
    if (packet == nullptr || message == nullptr ||
        packet_length < UART_TRANSPORT_COMMON_HEADER_SIZE ||
        packet[0] != UART_BITSTREAM_SYNC_1 ||
        packet[1] != UART_BITSTREAM_SYNC_2) {
        return false;
    }

    if (packet[2] > static_cast<uint8_t>(TransportMessageType::Ack)) {
        return false;
    }

    TransportMessageType type = static_cast<TransportMessageType>(packet[2]);
    uint16_t sequence = (static_cast<uint16_t>(packet[3]) << 8) | packet[4];

    if (type == TransportMessageType::Ack) {
        if (packet_length != UART_TRANSPORT_COMMON_HEADER_SIZE) {
            return false;
        }

        message->type = type;
        message->sequence = sequence;
        message->bit_count = 0;
        return true;
    }

    if (packet_length < UART_TRANSPORT_DATA_HEADER_SIZE) {
        return false;
    }

    size_t bit_count = (static_cast<size_t>(packet[5]) << 8) | packet[6];
    if (bit_count == 0 || bit_count > MAX_FRAME_BITS) {
        return false;
    }

    size_t payload_size = (bit_count + 7) / 8;
    if (packet_length != UART_TRANSPORT_DATA_HEADER_SIZE + payload_size) {
        return false;
    }

    uint8_t remainder = bit_count % 8;
    if (remainder != 0) {
        uint8_t unused_mask = (1U << (8 - remainder)) - 1U;
        if ((packet[packet_length - 1] & unused_mask) != 0) {
            return false;
        }
    }

    size_t bits_written = 0;
    if (!unpackBits(packet + UART_TRANSPORT_DATA_HEADER_SIZE, payload_size, bit_count, message->bits, MAX_FRAME_BITS, &bits_written) ||
        bits_written != bit_count) {
        return false;
    }

    message->type = type;
    message->sequence = sequence;
    message->bit_count = bit_count;
    return true;
}