#pragma once
#include <stdint.h>

//The two operating modes available
enum indicator_mode { NORMAL, RACE };

// Full extended state of the indicator state machine.
struct full_state {
    indicator_mode mode = NORMAL; // Selected operating mode
    uint32_t rpm = 0;              // Last valid RPM
    uint8_t gear = 1;              // Last valid gear
    uint32_t savedClock = 0;       // Time of last valid frame
    bool activated = false;        // Indicator activation flag
    bool ended = false;            // Communication timeout flag
    bool previousButton = false;   // Previous button input
};

// Maximum time without a valid CAN frame (milliseconds).
constexpr uint32_t DATA_TIMEOUT_MS = 30000;

// Executes one step of the extended state machine.
//
// Inputs:
//   current: Current full state.
//   newCanFrame: Whether a new CAN frame was received.
//   receivedRPM: Received engine RPM.
//   receivedGear: Received gear.
//   button: Current button input.
//   clock: Current time in milliseconds.
//
// Output: Updated full state.
//
// Side effects: None.
full_state updateSM(full_state current, bool newCanFrame,
                    uint32_t receivedRPM,
                    uint8_t receivedGear, bool button,
                    uint32_t clock);
