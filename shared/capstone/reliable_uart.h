#ifndef RELIABLE_UART_H
#define RELIABLE_UART_H

#include <stddef.h>
#include <stdint.h>
#include "uart_bitstream.h"

// stop-and-wait reliability layer. caller supplies time so this class is
// deterministic in host tests and does not depend directly on millis().
class ReliableUART {
public:
    enum class TxStatus : uint8_t {
        Idle,
        Pending,
        Acknowledged,
        Failed
    };

    static const uint8_t DEFAULT_MAX_RETRIES = 3;
    static const uint32_t DEFAULT_ACK_TIMEOUT_MS = 100;

    explicit ReliableUART(UARTBitstream& transport, uint32_t ack_timeout_ms = DEFAULT_ACK_TIMEOUT_MS, uint8_t max_retries = DEFAULT_MAX_RETRIES);

    // starts one reliable transmission. returns false if another is pending
    // or if the initial transport write fails.
    bool send(const CANFrame& frame, uint32_t now_ms);

    // processes incoming DATA/ACK records and retransmission timers. returns
    // true exactly when a newly accepted application frame is delivered.
    bool poll(uint32_t now_ms, CANFrame& received);

    TxStatus transmitStatus() const;
    bool transmissionPending() const;
    uint8_t retriesUsed() const;
    uint16_t pendingSequence() const;

private:
    UARTBitstream& transport;
    uint32_t ack_timeout_ms;
    uint8_t max_retries;

    TxStatus tx_status;
    bool has_pending;
    CANFrame pending_frame;
    uint16_t next_sequence;
    uint16_t pending_sequence;
    uint32_t last_send_ms;
    uint8_t retries;

    bool has_last_received;
    uint16_t last_received_sequence;
    uint16_t next_expected_sequence;

    void handleTimeout(uint32_t now_ms);
};

#endif