#include "can_frame.h"

bool CANFrameValid(const CANFrame& frame) {
    // check id sizes 
    if (frame.extended && frame.id > EXTENDED_ID_MAX) {
        return false;
    }
    if (!frame.extended && frame.id > STANDARD_ID_MAX) {
        return false;
    }
    // check dlc size
    if (frame.dlc > CAN_MAX_PAYLOAD) {
        return false;
    }
    // check it has a frame type
    switch (frame.type) {
        case CANFrameType::Data:
        case CANFrameType::Remote:
            return true;
        default:
            return false;
    }
}
