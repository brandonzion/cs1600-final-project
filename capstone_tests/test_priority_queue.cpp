#include <cassert>
#include <cstdio>
#include "../shared/capstone/priority_queue.h"

static CANFrame frame(uint32_t id, bool extended,
                      CANFrameType type = CANFrameType::Data) {
    CANFrame value = {};
    value.id = id;
    value.extended = extended ? 1 : 0;
    value.dlc = 0;
    value.type = type;
    return value;
}

static void testAscendingIdentifierPriority() {
    CANPriorityQueue queue;
    assert(queue.enqueue(frame(0x500, false)));
    assert(queue.enqueue(frame(0x100, false)));
    assert(queue.enqueue(frame(0x300, false)));
    CANFrame out = {};
    assert(queue.dequeue(out) && out.id == 0x100);
    assert(queue.dequeue(out) && out.id == 0x300);
    assert(queue.dequeue(out) && out.id == 0x500);
    assert(queue.empty());
}

static void testStandardWinsAgainstExtendedWithSameBaseId() {
    CANPriorityQueue queue;
    const uint32_t base = 0x123;
    const uint32_t extended_id = (base << 18) | 0x2AAAA;
    assert(queue.enqueue(frame(extended_id, true)));
    assert(queue.enqueue(frame(base, false)));
    CANFrame out = {};
    assert(queue.dequeue(out));
    assert(!out.extended && out.id == base);
    assert(queue.dequeue(out));
    assert(out.extended && out.id == extended_id);
}

static void testDataWinsAgainstRemoteForSameIdentifier() {
    CANPriorityQueue queue;
    assert(queue.enqueue(frame(0x321, false, CANFrameType::Remote)));
    assert(queue.enqueue(frame(0x321, false, CANFrameType::Data)));
    CANFrame out = {};
    assert(queue.dequeue(out) && out.type == CANFrameType::Data);
    assert(queue.dequeue(out) && out.type == CANFrameType::Remote);
}

static void testCapacityAndInvalidFrames() {
    CANPriorityQueue queue;
    for (size_t i = 0; i < CAN_TX_QUEUE_CAPACITY; ++i) {
        assert(queue.enqueue(frame(static_cast<uint32_t>(i), false)));
    }
    assert(queue.full());
    assert(!queue.enqueue(frame(0x100, false)));
    assert(!queue.enqueue(frame(0x800, false)));
    CANFrame out = {};
    for (size_t i = 0; i < CAN_TX_QUEUE_CAPACITY; ++i) assert(queue.dequeue(out));
    assert(!queue.dequeue(out));
}

int main() {
    testAscendingIdentifierPriority();
    testStandardWinsAgainstExtendedWithSameBaseId();
    testDataWinsAgainstRemoteForSameIdentifier();
    testCapacityAndInvalidFrames();
    std::puts("CAN priority queue tests passed");
    return 0;
}
