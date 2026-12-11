#include "reliable_uart.h"
#include "../can/decoder.h"

ReliableUART::ReliableUART(UARTBitstream& bitstream, uint32_t timeout_ms, uint8_t retry_limit)
    : transport(bitstream),
      ack_timeout_ms(timeout_ms),
      max_retries(retry_limit),
      tx_status(TxStatus::Idle),
      has_pending(false),
      pending_frame{},
      next_sequence(0),
      pending_sequence(0),
      last_send_ms(0),
      retries(0),
      has_last_received(false),
      last_received_sequence(0),
      next_expected_sequence(0) {}

// transmits a valid CAN frame over UART and tracks it as pending until acknowledged.
bool ReliableUART::send(const CANFrame& frame, uint32_t now_ms) {
    if (has_pending || !frameValid(frame)) {
        return false;
    }

    uint16_t sequence = next_sequence++;
    if (!transport.sendData(frame, sequence)) {
        return false;
    }

    pending_frame = frame;
    pending_sequence = sequence;
    last_send_ms = now_ms;
    retries = 0;
    has_pending = true;
    tx_status = TxStatus::Pending;
    return true;
}

// checks for ACK timeout and retries sending the pending frame up to max_retries.
void ReliableUART::handleTimeout(uint32_t now_ms) {
    uint32_t elapsed = now_ms - last_send_ms;
    if (!has_pending || ack_timeout_ms == 0 || elapsed < ack_timeout_ms) {
        return;
    }

    if (retries < max_retries) {
        if (transport.sendData(pending_frame, pending_sequence)) {
            ++retries;
            last_send_ms = now_ms;
        } else {
            // a local UART write failure is terminal; retrying a partial write
            // could produce an ambiguous stream of bytes.
            has_pending = false;
            tx_status = TxStatus::Failed;
        }
    } else {
        has_pending = false;
        tx_status = TxStatus::Failed;
    }
}

// processes incoming ACKs and data frames, sending ACKs for valid in-order frames.
bool ReliableUART::poll(uint32_t now_ms, CANFrame& received) {
    TransportMessage message = {};

    while (transport.receive(message)) {
        if (message.type == TransportMessageType::Ack) {
            if (has_pending && message.sequence == pending_sequence) {
                has_pending = false;
                tx_status = TxStatus::Acknowledged;
            }
            continue;
        }

        CANFrame decoded = {};
        if (!decodeBitsToFrame(message.bits, message.bit_count, &decoded)) {
            continue; // invalid CAN-style frame: never ACK it.
        }

        // stop-and-wait allows only one unacknowledged record. re-ACK the most
        // recently accepted sequence, but never deliver it twice.
        if (has_last_received && message.sequence == last_received_sequence) {
            transport.sendAck(message.sequence);
            continue;
        }

        // stop-and-wait records are accepted in sequence. a future or stale
        // sequence is discarded without ACK so the sender retries its pending
        // record rather than allowing an out-of-order application delivery.
        if (message.sequence != next_expected_sequence) {
            continue;
        }

        transport.sendAck(message.sequence);
        last_received_sequence = message.sequence;
        has_last_received = true;
        next_expected_sequence = message.sequence + 1;
        received = decoded;
        handleTimeout(now_ms);
        return true;
    }

    handleTimeout(now_ms);
    return false;
}

ReliableUART::TxStatus ReliableUART::transmitStatus() const {
    return tx_status;
}

bool ReliableUART::transmissionPending() const {
    return has_pending;
}

uint8_t ReliableUART::retriesUsed() const {
    return retries;
}

uint16_t ReliableUART::pendingSequence() const {
    return pending_sequence;
}