#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include <Arduino.h>
#include "../shared/capstone/reliable_uart.h"

static CANFrame makeFrame(uint32_t id, uint8_t dlc, uint8_t seed) {
    CANFrame frame = {};
    frame.id = id;
    frame.extended = id > 0x7FF;
    frame.dlc = dlc;
    frame.type = CANFrameType::Data;
    for (uint8_t i = 0; i < dlc; ++i) {
        frame.data[i] = static_cast<uint8_t>(seed + i * 13);
    }
    return frame;
}

static void assertSameFrame(const CANFrame& actual, const CANFrame& expected) {
    assert(actual.id == expected.id);
    assert(actual.extended == expected.extended);
    assert(actual.dlc == expected.dlc);
    assert(actual.type == expected.type);
    assert(std::memcmp(actual.data, expected.data, expected.dlc) == 0);
}

static void testSuccessfulAcknowledgment() {
    Stream a_port, b_port;
    a_port.peer = &b_port;
    b_port.peer = &a_port;
    UARTBitstream a_transport(a_port), b_transport(b_port);
    ReliableUART a(a_transport), b(b_transport);

    const CANFrame expected = makeFrame(0x1ABCDE, 8, 0x30);
    assert(a.send(expected, 10));
    assert(a.transmitStatus() == ReliableUART::TxStatus::Pending);

    CANFrame received = {};
    assert(b.poll(11, received));
    assertSameFrame(received, expected);
    assert(a.poll(12, received) == false);
    assert(a.transmitStatus() == ReliableUART::TxStatus::Acknowledged);
    assert(!a.transmissionPending());
    assert(a.retriesUsed() == 0);
}

static void testLostAckRetransmissionAndDuplicateSuppression() {
    Stream a_port, b_port;
    a_port.peer = &b_port;
    b_port.peer = &a_port;
    UARTBitstream a_transport(a_port), b_transport(b_port);
    ReliableUART a(a_transport), b(b_transport);

    const CANFrame expected = makeFrame(0x456, 4, 0x70);
    assert(a.send(expected, 0));

    CANFrame received = {};
    // Drop the first ACK by temporarily disconnecting B's transmit direction.
    b_port.peer = nullptr;
    assert(b.poll(1, received));
    assertSameFrame(received, expected);
    assert(a.poll(99, received) == false);
    assert(a.transmissionPending());

    // The timeout causes the same sequence/frame to be retransmitted.
    b_port.peer = &a_port;
    a.poll(100, received);
    assert(a.transmissionPending());
    assert(a.retriesUsed() == 1);

    // B recognizes the duplicate, ACKs it again, but does not deliver it twice.
    assert(!b.poll(101, received));
    assert(a.poll(102, received) == false);
    assert(a.transmitStatus() == ReliableUART::TxStatus::Acknowledged);
    assert(!a.transmissionPending());
}

static void testRetryLimitAndFailureStatus() {
    Stream a_port, b_port;
    a_port.peer = &b_port;
    // B has no return path, so all ACKs are lost.
    UARTBitstream a_transport(a_port), b_transport(b_port);
    ReliableUART a(a_transport, 50, 2), b(b_transport);

    const CANFrame frame = makeFrame(0x123, 1, 0x11);
    assert(a.send(frame, 0));
    CANFrame received = {};

    assert(b.poll(1, received));
    a.poll(50, received);
    assert(a.transmitStatus() == ReliableUART::TxStatus::Pending);
    assert(a.retriesUsed() == 1);

    // Receiver sees the retry as a duplicate and still cannot return the ACK.
    b.poll(51, received);
    a.poll(100, received);
    assert(a.transmitStatus() == ReliableUART::TxStatus::Pending);
    assert(a.retriesUsed() == 2);

    b.poll(101, received);
    a.poll(150, received);
    assert(a.transmitStatus() == ReliableUART::TxStatus::Failed);
    assert(!a.transmissionPending());
    assert(a.retriesUsed() == 2);
}

static void testBusySenderRejectsSecondFrame() {
    Stream port;
    UARTBitstream transport(port);
    ReliableUART link(transport);
    const CANFrame first = makeFrame(0x100, 1, 0x01);
    const CANFrame second = makeFrame(0x101, 1, 0x02);
    assert(link.send(first, 0));
    assert(!link.send(second, 1));
}

static void testUnexpectedSequenceAndMismatchedAckAreIgnored() {
    Stream a_port, b_port;
    a_port.peer = &b_port;
    b_port.peer = &a_port;
    UARTBitstream a_transport(a_port), b_transport(b_port);
    ReliableUART sender(a_transport), receiver(b_transport);

    const CANFrame frame = makeFrame(0x222, 2, 0x55);
    // Receiver starts a session expecting sequence zero, so sequence one is
    // discarded without ACK or application delivery.
    assert(a_transport.sendData(frame, 1));
    CANFrame received = {};
    assert(!receiver.poll(0, received));
    assert(b_port.written.empty());

    // A mismatched ACK must not complete a pending sequence-zero send.
    assert(sender.send(frame, 1));
    assert(b_transport.sendAck(1));
    sender.poll(2, received);
    assert(sender.transmissionPending());
    assert(sender.transmitStatus() == ReliableUART::TxStatus::Pending);
}

int main() {
    testSuccessfulAcknowledgment();
    testLostAckRetransmissionAndDuplicateSuppression();
    testRetryLimitAndFailureStatus();
    testBusySenderRejectsSecondFrame();
    testUnexpectedSequenceAndMismatchedAckAreIgnored();
    std::puts("Reliable UART tests passed");
    return 0;
}
