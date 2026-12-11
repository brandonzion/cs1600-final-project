#ifndef DECODER_H
#define DECODER_H

#include "bits.h"
#include "../can_frame.h"

// decode a full bitstream from [SOF, EOF] to a CANFrame
// input = stuffed [SOF, CRC] + unstuffed 10-bit trailer. 
bool decodeBitsToFrame(const uint8_t* bits, size_t bit_count, CANFrame* output);

#endif
