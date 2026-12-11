#include "bit_packing.h"

// packs an array of single-bit values (0 or 1) into MSB-first bytes.
// validates all inputs before modifying output. returns false on null pointers,
// non-binary input values, or insufficient output capacity.
bool packBits(const uint8_t* bits, size_t bit_count, uint8_t* output, size_t output_capacity, size_t* bytes_written) {
    if (bytes_written == nullptr || (bits == nullptr && bit_count != 0)) {
        return false;
    }

    size_t required_bytes = bit_count / 8 + (bit_count % 8 != 0);
    if (required_bytes > output_capacity || (output == nullptr && required_bytes != 0)) {
        return false;
    }

    // validate all bits before modifying the output buffer.
    for (size_t i = 0; i < bit_count; ++i) {
        if (bits[i] > 1) {
            return false;
        }
    }

    for (size_t i = 0; i < required_bytes; ++i) {
        output[i] = 0;
    }

    for (size_t i = 0; i < bit_count; ++i) {
        if (bits[i] == 1) {
            output[i / 8] |= (1U << (7 - (i % 8)));
        }
    }

    *bytes_written = required_bytes;
    return true;
}

// unpacks valid_bit_count bits from MSB-first bytes into an array of 0/1 values.
// returns false on null pointers, size overflow, or insufficient output capacity.
bool unpackBits(const uint8_t* bytes, size_t byte_count, size_t valid_bit_count, uint8_t* output, size_t output_capacity, size_t* bits_written) {
    if (bits_written == nullptr || (bytes == nullptr && byte_count != 0)) {
        return false;
    }

    // prevent overflow in byte_count * 8 before bounds checking.
    if (byte_count > (static_cast<size_t>(-1) / 8) ||
        valid_bit_count > byte_count * 8 ||
        valid_bit_count > output_capacity ||
        (output == nullptr && valid_bit_count != 0)) {
        return false;
    }

    for (size_t i = 0; i < valid_bit_count; ++i) {
        output[i] = (bytes[i / 8] >> (7 - (i % 8))) & 1U;
    }

    *bits_written = valid_bit_count;
    return true;
}