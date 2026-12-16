#ifndef CAN_INTERFACE_H
#define CAN_INTERFACE_H

#include "can_frame.h"

// shared interface for UART CAN and custom bit-level CAN capstone.
class CANInterface {
public:
    // queues or transmits a CAN frame over the underlying transport/bus.
    // in: frame | out: true if accepted/sent | side effects: driver-dependent tx state or I/O.
    virtual bool send(const CANFrame &frame) = 0;

    // polls for and retrieves the next available received CAN frame.
    // in: frame (output ref) | out: true if a frame was retrieved | side effects: advances rx queue/buffer.
    virtual bool receive(CANFrame &frame) = 0;

    // advances non-blocking driver background tasks (timers, retries, bus polling).
    // in: none | out: none | side effects: driver-dependent state transitions and I/O.
    virtual void update() = 0;

    // virtual destructor, so deleting any derived CAN driver classes goes through a CANInterface pointer
    virtual ~CANInterface() {}
};

#endif