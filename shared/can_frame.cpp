#include "can_frame.h"

// validates a CANFrame's extended flag, identifier range, DLC length, and frame type.
// in: frame | out: true if valid, false otherwise | side effects: none.
bool frameValid(const CANFrame& frame) {
    if (frame.extended > 1) {
        return false; 
    }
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