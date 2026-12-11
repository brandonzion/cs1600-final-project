#include "stuffing.h"
// TODO 
// applies CAN bit-stuffing to the unstuffed region (SOF through 15-bit CRC).
// after 5 consecutive identical bits, inserts 1 opposite bit which counts as the
// first bit of the next run. returns false on null pointers, non-binary inputs,
// or if the input exceeds CAN_MAX_UNSTUFFED_REGION_BITS.
bool stuffBits(const uint8_t* input, size_t input_length, CANBitBuffer* output) {
    if (output == nullptr || (input == nullptr && input_length != 0) ||
        input_length > MAX_UNSTUFFED_BITS) {
        return false;
    }

    CANBitBuffer result = {};
    uint8_t previous_bit = 0;
    uint8_t consecutive_count = 0;

    for (size_t i = 0; i < input_length; ++i) {
        uint8_t bit = input[i];
        if (bit > 1 || result.length >= MAX_STUFFED_BITS) {
            return false;
        }

        result.bits[result.length++] = bit;

        if (consecutive_count == 0 || bit != previous_bit) {
            previous_bit = bit;
            consecutive_count = 1;
        } else {
            ++consecutive_count;
        }

        // insert an inverted stuff bit after 5 consecutive identical bits.
        if (consecutive_count == 5) {
            uint8_t stuff_bit = bit ^ 1;
            if (result.length >= MAX_STUFFED_BITS) {
                return false;
            }

            result.bits[result.length++] = stuff_bit;

            // the inserted bit counts as the first bit of the next run.
            previous_bit = stuff_bit;
            consecutive_count = 1;
        }
    }

    *output = result;
    return true;
}

// TODO 
// Destuff a known-length region. `consumed` reports how many wire bits belong
// to the stuffed region, excluding the unstuffed trailer.
bool destuffBits(const uint8_t* input, size_t input_length,
                    size_t expected_output_length, CANBitBuffer* output,
                    size_t* consumed) {
    if (output == nullptr || consumed == nullptr ||
        (input == nullptr && input_length != 0) ||
        expected_output_length > MAX_UNSTUFFED_BITS) {
        return false;
    }

    CANBitBuffer result = {};
    size_t cursor = 0;
    uint8_t previous_bit = 0;
    uint8_t consecutive_count = 0;

    while (result.length < expected_output_length) {
        if (consecutive_count == 5) {
            if (cursor >= input_length || input[cursor] > 1 || input[cursor] == previous_bit) return false;
            previous_bit = input[cursor++];
            consecutive_count = 1;
        }
        if (cursor >= input_length || input[cursor] > 1) return false;
        const uint8_t bit = input[cursor++];
        result.bits[result.length++] = bit;
        if (consecutive_count == 0 || bit != previous_bit) {
            previous_bit = bit;
            consecutive_count = 1;
        } else {
            ++consecutive_count;
        }
    }

    // The stuff bit is still required when the final data bit makes a run of 5.
    if (consecutive_count == 5) {
        if (cursor >= input_length || input[cursor] > 1 || input[cursor] == previous_bit) return false;
        ++cursor;
    }

    *output = result;
    *consumed = cursor;
    return true;
}
