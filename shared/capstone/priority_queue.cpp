#include "priority_queue.h"

CANPriorityQueue::CANPriorityQueue() : frames{}, count(0) {}

// compares CAN arbitration priority between two frames (-1 if a wins, 1 if b wins, 0 if equal).
// lower identifier values have higher priority; standard frames beat extended frames with
// matching base IDs, and data frames beat remote frames with matching IDs.
int CANPriorityQueue::comparePriority(const CANFrame& a, const CANFrame& b) {
    uint32_t a_base = a.id;
    if (a.extended) {
        a_base = a.id >> 18;
    }

    uint32_t b_base = b.id;
    if (b.extended) {
        b_base = b.id >> 18;
    }

    // arbitration first compares the leading 11 identifier bits.
    if (a_base < b_base) {
        return -1;
    }
    if (a_base > b_base) {
        return 1;
    }

    // if base IDs match, the standard frame wins at the IDE bit (dominant 0 vs recessive 1).
    if (a.extended != b.extended) {
        if (a.extended) {
            return 1;
        }
        return -1;
    }

    // both frames are extended: compare the remaining 18 identifier bits.
    if (a.extended) {
        if (a.id < b.id) {
            return -1;
        }
        if (a.id > b.id) {
            return 1;
        }
    }

    // for identical identifiers, data frames win over remote frames at the RTR bit.
    if (a.type != b.type) {
        if (a.type == CANFrameType::Data) {
            return -1;
        }
        return 1;
    }

    return 0;
}

// inserts a valid frame into the queue ordered from highest to lowest CAN priority.
bool CANPriorityQueue::enqueue(const CANFrame& frame) {
    if (count >= CAN_TX_QUEUE_CAPACITY || !frameValid(frame)) {
        return false;
    }

    size_t insert_at = count;
    while (insert_at > 0 && comparePriority(frame, frames[insert_at - 1]) < 0) {
        frames[insert_at] = frames[insert_at - 1];
        --insert_at;
    }

    frames[insert_at] = frame;
    ++count;
    return true;
}

// removes and returns the highest-priority frame at the front of the queue.
bool CANPriorityQueue::dequeue(CANFrame& frame) {
    if (count == 0) {
        return false;
    }

    frame = frames[0];
    for (size_t i = 1; i < count; ++i) {
        frames[i - 1] = frames[i];
    }

    --count;
    return true;
}

size_t CANPriorityQueue::size() const {
    return count;
}

bool CANPriorityQueue::empty() const {
    return count == 0;
}

bool CANPriorityQueue::full() const {
    return count == CAN_TX_QUEUE_CAPACITY;
}