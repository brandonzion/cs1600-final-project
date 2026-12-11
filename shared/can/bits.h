#ifndef BITS_H
#define BITS_H

#include <stddef.h>
#include <stdint.h>

// constants and storage for classical CAN frames (both standard (11-bit ID) and extended (29-bit ID) frame formats)
// by bit division (not bytes!).  
// purpose: organize bits in a static buffer instead of dynamically allocating storage. 

// unstuffed frame trailer: CRC delimiter (1) + ACK slot (1) + ACK delimiter (1) + EOF (7).
const size_t FRAME_TRAILER_BITS = 1 + 1 + 1 + 7;

// IFS/intermission RECESSIVE bits between frames, they aren't a part of the encoded frame.
const size_t IFS_BITS = 3;

// STANDARD 
// standard CAN (11-bit ID) max destuffed region: 98 bits, including:
    // SOF (1), ID (11), RTR (1), IDE (1), reserved bit r0 (1),
    // DLC (4), data bytes (8 bytes = 64 bits), CRC (15)
const size_t STD_MAX_UNSTUFFED_BITS = 98;

// worst-case stuffing inserts 1 bit after the first 5 identical bits,
// then 1 bit after every 4 additional bits (the stuff bit counts toward the next run).
// for 98 input bits this is 1 + floor((98 - 5) / 4) = 24 stuff bits (98 + 24 = 122).
const size_t STD_MAX_STUFFED_BITS = 122;

// max standard stuffed frame from SOF to EOF 
// 122 + 10 = 132 bits
// the IFS bits (3) aren't a part of the encoded frame
const size_t STD_MAX_FRAME_BITS = STD_MAX_STUFFED_BITS + FRAME_TRAILER_BITS;

// EXTENDED
// extended CAN (29-bit ID) max destuffed region: 118 bits, including:
    // SOF (1), ID 28-18 (11), SRR (1), IDE (1), ID 17-0 (18), RTR (1),
    // reserved bits r1 and r0 (2), DLC (4), data bytes (64), CRC (15)
const size_t EXT_MAX_UNSTUFFED_BITS = 118;

// worst-case stuffing for 118 input bits is 1 + floor((118 - 5) / 4) = 29 stuff bits (118 + 29 = 147).
const size_t EXT_MAX_STUFFED_BITS = 147;

// max extended stuffed frame from SOF to EOF
// 147 + 10 = 157 bits
// the IFS bits (3) aren't a part of the encoded frame
const size_t EXT_MAX_FRAME_BITS = EXT_MAX_STUFFED_BITS + FRAME_TRAILER_BITS;

// initialize the max to extended version so we have ample space to begin with  
const size_t MAX_UNSTUFFED_BITS = EXT_MAX_UNSTUFFED_BITS;
const size_t MAX_STUFFED_BITS = EXT_MAX_STUFFED_BITS;
const size_t MAX_FRAME_BITS = EXT_MAX_FRAME_BITS;

// an array-like struct to hold bits
struct CANBitBuffer {
    uint8_t bits[MAX_FRAME_BITS];
    size_t length;
};

#endif
