#ifndef CAN_CRC_H
#define CAN_CRC_H

#include <stddef.h>
#include <stdint.h>

// classical CAN cyclic redundancy check (CRC) for an 8-byte payload. 
// doing it in software here and checking against a library implementation for testing. 
// if the received CRC isn't 0, the message is corrupted and requires retransmission.

// polynomial used: x^15 + x^14 + x^10 + x^8 + x^7 + x^4 + x^3 + 1
// the data frames fields used: SOF to data fields, including: 
    // SOF, ID 28-18 (11-bit ID), SRR, IDE, ID 17–0 (18 more bits for 
    // extended frame), RTR, reserved bits (r1, r0), DLC, data bytes
// for a remote frame, the data field is not included in the CRC calculation.

// 0x4599 = 0b 0100 0101 1001 1001 (15-bit value: 100 0101 1001 1001)
// each 1 correlates to a term in the polynomial, and its position correlates to the exponent of x.
// highest power is always 1 for CRC notation, so the interpret the bit as 1100 0101 1001 1001. 
const uint16_t CRC_POLYNOMIAL = 0x4599; 

// 0x7FFF = 0b 0111 1111 1111 1111 
// mask to keep the CRC value to 15 bits
const uint16_t CRC_MASK = 0x7FFF;

// returns false for a null input with nonzero bit_count or a null crc_out.
bool CRC(const uint8_t* bits, size_t bit_count, uint16_t* crc_out);

#endif 
