#ifndef PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_H

#include <stddef.h>
#include <stdint.h>
#include "../can_frame.h"

// small fixed-capacity transmit queue without dynamic allocation.
const size_t CAN_TX_QUEUE_CAPACITY = 8;

class CANPriorityQueue {
public:
    CANPriorityQueue();

    bool enqueue(const CANFrame& frame);
    bool dequeue(CANFrame& frame);
    size_t size() const;
    bool empty() const;
    bool full() const;

    // negative: a has higher priority; positive: b has higher priority; zero: tie.
    static int comparePriority(const CANFrame& a, const CANFrame& b);

private:
    CANFrame frames[CAN_TX_QUEUE_CAPACITY];
    size_t count;
};

#endif