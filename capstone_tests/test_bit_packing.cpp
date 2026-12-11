#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "../shared/capstone/bit_packing.h"
#include "../shared/can/bits.h"

static void roundTrip(const uint8_t* input, size_t bit_count) {
    const size_t byte_capacity = bit_count / 8 + (bit_count % 8 != 0);
    uint8_t packed[MAX_FRAME_BITS] = {};
    uint8_t unpacked[MAX_FRAME_BITS] = {};
    size_t bytes_written = 0;
    size_t bits_written = 0;

    assert(packBits(input, bit_count, packed, byte_capacity, &bytes_written));
    assert(bytes_written == byte_capacity);
    assert(unpackBits(packed, bytes_written, bit_count, unpacked, MAX_FRAME_BITS, &bits_written));
    assert(bits_written == bit_count);
    assert(bit_count == 0 || std::memcmp(input, unpacked, bit_count) == 0);
}

static void known_byte_order() {
    const uint8_t bits[] = {1, 0, 1, 1, 0, 0, 1, 0};
    uint8_t packed = 0;
    size_t written = 0;
    assert(packBits(bits, 8, &packed, 1, &written));
    assert(written == 1 && packed == 0xB2);
}

static void partial_bytes() {
    const uint8_t one[] = {1};
    const uint8_t seven[] = {1, 0, 1, 1, 0, 0, 1};
    const uint8_t nine[] = {1, 0, 1, 1, 0, 0, 1, 0, 1};
    roundTrip(one, sizeof(one));
    roundTrip(seven, sizeof(seven));
    roundTrip(nine, sizeof(nine));

    uint8_t packed = 0xFF;
    size_t written = 0;
    assert(packBits(seven, 7, &packed, 1, &written));
    assert(packed == 0xB2); // final unused bit is zero padding
}

static void maximum_frame() {
    uint8_t bits[MAX_FRAME_BITS];
    for (size_t i = 0; i < MAX_FRAME_BITS; ++i) bits[i] = static_cast<uint8_t>(i % 2);
    roundTrip(bits, MAX_FRAME_BITS);
}

static void patterns() {
    uint8_t bits[MAX_FRAME_BITS];
    for (size_t i = 0; i < MAX_FRAME_BITS; ++i) bits[i] = 0;
    roundTrip(bits, MAX_FRAME_BITS);
    for (size_t i = 0; i < MAX_FRAME_BITS; ++i) bits[i] = 1;
    roundTrip(bits, MAX_FRAME_BITS);
    for (size_t i = 0; i < MAX_FRAME_BITS; ++i) bits[i] = static_cast<uint8_t>(i % 2);
    roundTrip(bits, MAX_FRAME_BITS);
}

static void rejects_invalid_inputs() {
    const uint8_t bits[] = {0, 1, 2};
    uint8_t output[2] = {};
    size_t written = 99;

    assert(!packBits(bits, 3, output, sizeof(output), &written));
    assert(!packBits(bits, 3, output, 0, &written));
    assert(!packBits(nullptr, 1, output, sizeof(output), &written));
    assert(!packBits(bits, 1, output, sizeof(output), nullptr));

    const uint8_t byte = 0xAA;
    assert(!unpackBits(&byte, 1, 9, output, sizeof(output), &written));
    assert(!unpackBits(&byte, 1, 8, output, 7, &written));
    assert(!unpackBits(nullptr, 1, 1, output, sizeof(output), &written));
    assert(!unpackBits(&byte, 1, 1, output, sizeof(output), nullptr));
}

static void empty_input() {
    size_t bytes_written = 99;
    size_t bits_written = 99;
    assert(packBits(nullptr, 0, nullptr, 0, &bytes_written));
    assert(bytes_written == 0);
    assert(unpackBits(nullptr, 0, 0, nullptr, 0, &bits_written));
    assert(bits_written == 0);
}

int main() {
    known_byte_order();
    partial_bytes();
    maximum_frame();
    patterns();
    rejects_invalid_inputs();
    empty_input();
    std::puts("bit packing tests passed");
    return 0;
}
