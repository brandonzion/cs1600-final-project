#ifndef UART_BITSTREAM_H
#define UART_BITSTREAM_H

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>
#include "../can_frame.h"
#include "transport_frame.h"

class UARTBitstream {
public:
    explicit UARTBitstream(Stream& port);

    // original compatibility interface.
    bool send(const CANFrame& frame);
    bool receive(CANFrame& frame);

    // reliability-layer interface.
    bool sendData(const CANFrame& frame, uint16_t sequence);
    bool sendAck(uint16_t sequence);
    bool receive(TransportMessage& message);

    void resetReceiver();

private:
    enum class ReceiveState : uint8_t {
        SyncFirst,
        SyncSecond,
        Header,
        DataLength,
        Payload
    };

    Stream& serial;
    ReceiveState state;

    uint8_t packet[UART_BITSTREAM_MAX_PACKET_SIZE];
    size_t packet_received;
    size_t packet_expected;

    void processSyncCandidate(uint8_t incoming);
    bool updateExpectedLength();
    bool finishPacket(TransportMessage& message);
};

#endif