#include <cassert>
#include <cstdint>
#include <cstdio>

#include "../shared/can/encoder.h"
#include "../shared/can/decoder.h"

static bool sameFrame(const CANFrame& a, const CANFrame& b) {
    if (a.id != b.id || a.extended != b.extended || a.dlc != b.dlc || a.type != b.type) {
        return false;
    }
    for (uint8_t i = 0; i < a.dlc; ++i) {
        if (a.data[i] != b.data[i]) return false;
    }
    return true;
}

static void roundTrip(bool extended, uint8_t dlc) {
    CANFrame original = {};
    original.extended = extended ? 1 : 0;
    original.id = extended ? 0x1ABCDE1UL : 0x5A3UL;
    original.dlc = dlc;
    original.type = CANFrameType::Data;

    // Include runs of zeros and ones so the maximum-payload cases exercise stuffing.
    const uint8_t payload[CAN_MAX_PAYLOAD] = {
        0xFF, 0x00, 0xF0, 0x0F, 0xAA, 0x55, 0xFF, 0x00
    };
    for (uint8_t i = 0; i < dlc; ++i) original.data[i] = payload[i];

    assert(frameValid(original));

    CANBitBuffer encoded = {};
    assert(buildStuffedBits(original, &encoded));
    assert(encoded.length > 0);
    assert(encoded.length <= MAX_FRAME_BITS);

    CANFrame decoded = {};
    assert(decodeBitsToFrame(encoded.bits, encoded.length, &decoded));
    assert(sameFrame(original, decoded));

    std::printf("  %s DLC %u: %zu encoded bits — passed\n",
                extended ? "extended" : "standard", dlc, encoded.length);
}

int main() {
    roundTrip(false, 0);
    roundTrip(false, 8);
    roundTrip(true, 0);
    roundTrip(true, 8);
    std::puts("CAN encoder/decoder round-trip tests passed");
    return 0;
}
