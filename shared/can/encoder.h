#ifndef ENCODER_H
#define ENCODER_H

#include "bits.h"
#include "../can_frame.h"

// build the destuffed bitstream from SOF to CRC. 
bool buildDestuffedBits(const CANFrame& frame, CANBitBuffer* output);

// build the fully stuffed bitstream from SOF through EOF (inclusive). 
// trailing bits (defined in bits.h) aren't stuffed, and IFS isn't included. 
bool buildStuffedBits(const CANFrame& frame, CANBitBuffer* output);

#endif
