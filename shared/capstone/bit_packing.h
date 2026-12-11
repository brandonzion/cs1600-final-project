#ifndef BIT_PACKING_H
#define BIT_PACKING_H

#include <stddef.h>
#include <stdint.h>

// packs individual 0/1 bits into bytes, most-significant bit first.
// the final byte is zero-padded when bit_count is not divisible by eight.
// on success, bytes_written receives ceil(bit_count / 8).
bool packBits(const uint8_t* bits, size_t bit_count, uint8_t* output, size_t output_capacity, size_t* bytes_written);

// unpacks bytes into individual 0/1 bits, most-significant bit first.
// only valid_bit_count bits are written; padding in the final byte is ignored.
// on success, bits_written receives valid_bit_count.
bool unpackBits(const uint8_t* bytes, size_t byte_count, size_t valid_bit_count, uint8_t* output, size_t output_capacity, size_t* bits_written);

#endif