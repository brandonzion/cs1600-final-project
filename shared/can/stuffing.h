#ifndef STUFFING_H
#define STUFFING_H

#include "bits.h"

// classical CAN bit stuffing for [SOF, CRC] fields. 
// puts an opposite bit after every 5 consecutive identical bits, and the newly added bit 
// counts towards the next run. 

// returns false for null pointers, non-binary input bits, or if input_length exceeds MAX_UNSTUFFED_BITS.
// TODO FIELDS 
bool stuffBits(const uint8_t* input, size_t input_length, CANBitBuffer* output);

// destuff bits by removing the stuff bits and validating structure. 
// need expected_output_length data bits recovered. 
bool destuffBits(const uint8_t* input, size_t input_length, size_t expected_output_length, CANBitBuffer* output, size_t* consumed);

#endif