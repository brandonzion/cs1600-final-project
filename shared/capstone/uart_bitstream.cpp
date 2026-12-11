#include "uart_bitstream.h"
#include "../can/encoder.h"
#include "../can/decoder.h"

UARTBitstream::UARTBitstream(Stream& port)
    : serial(port),
      state(ReceiveState::SyncFirst),
      packet{},
      packet_received(0),
      packet_expected(0) {}

// encodes a CAN frame into stuffed bits, wraps it in a DATA transport packet, and writes it to serial.
bool UARTBitstream::sendData(const CANFrame& frame, uint16_t sequence) {
    if (!frameValid(frame)) {
        return false;
    }

    CANBitBuffer encoded = {};
    if (!buildStuffedBits(frame, &encoded)) {
        return false;
    }

    uint8_t packet_buffer[UART_BITSTREAM_MAX_PACKET_SIZE] = {};
    size_t packet_length = 0;

    if (!buildDataPacket(encoded.bits, encoded.length, sequence, packet_buffer, sizeof(packet_buffer), &packet_length)) {
        return false;
    }

    return serial.write(packet_buffer, packet_length) == packet_length;
}

// builds an ACK transport packet for sequence and writes it to serial.
bool UARTBitstream::sendAck(uint16_t sequence) {
    uint8_t packet_buffer[UART_TRANSPORT_COMMON_HEADER_SIZE] = {};
    size_t packet_length = 0;

    if (!buildAckPacket(sequence, packet_buffer, sizeof(packet_buffer), &packet_length)) {
        return false;
    }

    return serial.write(packet_buffer, packet_length) == packet_length;
}

// sends a frame with default sequence number 0.
bool UARTBitstream::send(const CANFrame& frame) {
    return sendData(frame, 0);
}

// resets the packet parser state back to waiting for the first sync byte.
void UARTBitstream::resetReceiver() {
    state = ReceiveState::SyncFirst;
    packet_received = 0;
    packet_expected = 0;
}

// checks whether an unexpected byte is the start of a new sync sequence.
void UARTBitstream::processSyncCandidate(uint8_t incoming) {
    if (incoming == UART_BITSTREAM_SYNC_1) {
        packet[0] = incoming;
        packet_received = 1;
        state = ReceiveState::SyncSecond;
    } else {
        resetReceiver();
    }
}

// validates header fields as bytes arrive and computes the total expected packet length.
bool UARTBitstream::updateExpectedLength() {
    if (packet_received < UART_TRANSPORT_COMMON_HEADER_SIZE) {
        return true;
    }

    uint8_t type = packet[2];

    if (type == static_cast<uint8_t>(TransportMessageType::Ack)) {
        packet_expected = UART_TRANSPORT_COMMON_HEADER_SIZE;
        return true;
    }

    if (type != static_cast<uint8_t>(TransportMessageType::Data)) {
        return false;
    }

    if (packet_received < UART_TRANSPORT_DATA_HEADER_SIZE) {
        return true;
    }

    size_t bit_count = (static_cast<size_t>(packet[5]) << 8) | packet[6];

    if (bit_count == 0 || bit_count > MAX_FRAME_BITS) {
        return false;
    }

    packet_expected = UART_TRANSPORT_DATA_HEADER_SIZE + (bit_count + 7) / 8;
    return packet_expected <= sizeof(packet);
}

// parses the completed packet buffer into a TransportMessage.
bool UARTBitstream::finishPacket(TransportMessage& message) {
    return parseTransportMessage(packet, packet_received, &message);
}

// reads available bytes from serial and advances the packet receiver state machine.
// returns true when a complete, valid TransportMessage has been parsed.
bool UARTBitstream::receive(TransportMessage& message) {
    while (serial.available() > 0) {
        int read_value = serial.read();

        if (read_value < 0) {
            return false;
        }

        uint8_t incoming = read_value & 0xFF;

        if (state == ReceiveState::SyncFirst) {
            if (incoming == UART_BITSTREAM_SYNC_1) {
                packet[0] = incoming;
                packet_received = 1;
                state = ReceiveState::SyncSecond;
            }
            continue;
        }

        if (state == ReceiveState::SyncSecond) {
            if (incoming == UART_BITSTREAM_SYNC_2) {
                packet[1] = incoming;
                packet_received = 2;
                state = ReceiveState::Header;
            } else {
                processSyncCandidate(incoming);
            }
            continue;
        }

        if (packet_received >= sizeof(packet)) {
            resetReceiver();
            processSyncCandidate(incoming);
            continue;
        }

        packet[packet_received++] = incoming;

        if (!updateExpectedLength()) {
            resetReceiver();
            processSyncCandidate(incoming);
            continue;
        }

        if (packet_expected != 0 && packet_received == packet_expected) {
            bool valid = finishPacket(message);
            resetReceiver();

            if (valid) {
                return true;
            }
        }

        if (packet_received == UART_TRANSPORT_DATA_HEADER_SIZE &&
            packet[2] == static_cast<uint8_t>(TransportMessageType::Data)) {
            state = ReceiveState::Payload;
        } else if (packet_received < UART_TRANSPORT_COMMON_HEADER_SIZE) {
            state = ReceiveState::Header;
        } else if (packet_expected == 0) {
            state = ReceiveState::DataLength;
        }
    }

    return false;
}

// polls for incoming transport messages and decodes the next valid DATA frame.
bool UARTBitstream::receive(CANFrame& frame) {
    TransportMessage message = {};

    while (receive(message)) {
        if (message.type != TransportMessageType::Data) {
            continue;
        }

        CANFrame decoded = {};
        if (decodeBitsToFrame(message.bits, message.bit_count, &decoded)) {
            frame = decoded;
            return true;
        }
    }

    return false;
}