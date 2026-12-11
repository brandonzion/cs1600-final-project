#ifndef TRANSPORT_FRAME_H
#define TRANSPORT_FRAME_H

#include <stddef.h>
#include <stdint.h>
#include "../can/bits.h"

const uint8_t UART_BITSTREAM_SYNC_1 = 0xC3;
const uint8_t UART_BITSTREAM_SYNC_2 = 0x5A;

enum class TransportMessageType : uint8_t {
    Data = 0,
    Ack = 1
};

const size_t UART_TRANSPORT_COMMON_HEADER_SIZE = 5;
const size_t UART_TRANSPORT_DATA_HEADER_SIZE = 7;

const size_t UART_BITSTREAM_MAX_PAYLOAD_SIZE = (MAX_FRAME_BITS + 7) / 8;
const size_t UART_BITSTREAM_MAX_PACKET_SIZE = UART_TRANSPORT_DATA_HEADER_SIZE + UART_BITSTREAM_MAX_PAYLOAD_SIZE;

// decoded transport-layer message.
struct TransportMessage {
    TransportMessageType type;
    uint16_t sequence;
    size_t bit_count;
    uint8_t bits[MAX_FRAME_BITS];
};

// builds a DATA record containing an encoded CAN bitstream.
bool buildDataPacket(const uint8_t* bits, size_t bit_count, uint16_t sequence, uint8_t* packet, size_t packet_capacity, size_t* packet_length);

// builds an ACK record.
bool buildAckPacket(uint16_t sequence, uint8_t* packet, size_t packet_capacity, size_t* packet_length);

// parses a complete DATA or ACK record.
bool parseTransportMessage(const uint8_t* packet, size_t packet_length, TransportMessage* message);

#endif