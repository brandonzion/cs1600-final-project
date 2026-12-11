#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include <Arduino.h>
#include "../shared/capstone/uart_bitstream.h"

static CANFrame makeFrame(uint32_t id, bool extended, uint8_t dlc, uint8_t seed) {
    CANFrame frame = {};
    frame.id = id;
    frame.extended = extended ? 1 : 0;
    frame.dlc = dlc;
    frame.type = CANFrameType::Data;
    for (uint8_t i = 0; i < dlc; ++i) {
        frame.data[i] = static_cast<uint8_t>(seed + i * 17);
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

static void testBidirectionalStyleRoundTrip() {
    Stream tx;
    Stream rx;
    tx.peer = &rx;

    UARTBitstream sender(tx);
    UARTBitstream receiver(rx);

    const CANFrame cases[] = {
        makeFrame(0x321, false, 0, 0x10),
        makeFrame(0x7A5, false, 8, 0x20),
        makeFrame(0x1234567, true, 0, 0x30),
        makeFrame(0x1ABCDEFF, true, 8, 0x40)
    };

    for (const CANFrame& expected : cases) {
        assert(sender.send(expected));
        CANFrame actual = {};
        assert(receiver.receive(actual));
        assertSameFrame(actual, expected);
    }
}

static void testIncrementalReceiveAndBackToBackRecords() {
    Stream tx;
    Stream rx;
    UARTBitstream sender(tx);
    UARTBitstream receiver(rx);

    const CANFrame first = makeFrame(0x155, false, 3, 0x11);
    const CANFrame second = makeFrame(0x1234567, true, 5, 0x55);
    assert(sender.send(first));
    const size_t first_size = tx.written.size();
    assert(sender.send(second));

    // Feed the first record in fragments. The parser must retain its state.
    for (size_t i = 0; i < first_size; ++i) {
        rx.rx.push_back(tx.written[i]);
        CANFrame actual = {};
        const bool received = receiver.receive(actual);
        if (i + 1 < first_size) {
            assert(!received);
        } else {
            assert(received);
            assertSameFrame(actual, first);
        }
    }

    // Queue the second complete record after the first has been consumed.
    for (size_t i = first_size; i < tx.written.size(); ++i) {
        rx.rx.push_back(tx.written[i]);
    }
    CANFrame actual = {};
    assert(receiver.receive(actual));
    assertSameFrame(actual, second);
}

static void testInvalidFrameIsRejected() {
    Stream tx;
    UARTBitstream sender(tx);
    CANFrame invalid = makeFrame(0x800, false, 1, 0x12);
    assert(!sender.send(invalid));
    assert(tx.written.empty());
}

int main() {
    testBidirectionalStyleRoundTrip();
    testIncrementalReceiveAndBackToBackRecords();
    testInvalidFrameIsRejected();
    std::puts("UART bitstream transport tests passed");
    return 0;
}
