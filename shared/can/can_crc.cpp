#include "can_crc.h"

// assume bits are a binary stream of relevant CAN frame fields, destuffed, 
// and in transmission order (MSB-first within each serialized field/byte).
bool CRC(const uint8_t* bits, size_t bit_count, uint16_t* crc_out) {
    // error checking 
    if (crc_out == NULL) {
        return false;
    }
    if (bits == NULL && bit_count != 0) {
        return false;
    }

    // calculation 
    uint16_t crc = 0;
    for (size_t i = 0; i < bit_count; i++) {
        if (bits[i] != 0 && bits[i] != 1) {
            return false;
        }
        // get most significant bit of the current CRC value, shift the CRC value left by 1, and mask to 15 bits. 
        uint16_t msb = (crc >> 14) & 1;
        crc = (crc << 1) & CRC_MASK;
        // if the MSB of the CRC value isn't equal to the current bit, XOR the CRC value with the polynomial.
        if (msb != bits[i]) {
            crc = crc ^ CRC_POLYNOMIAL;
        }
    }

    *crc_out = crc;
    return true;
}