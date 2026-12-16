#pragma once
#include "state_machine.h"

// Total number of LEDs in the strip.
constexpr uint16_t LED_COUNT = 25;

// Duration of each flashing phase in milliseconds.
// A complete flashing cycle lasts 500 ms.
constexpr uint32_t FLASH_HALF_PERIOD_MS = 250;

// Represents the RGB color of an individual LED.
struct LedColor { uint8_t r, g, b; };

// Calculates the optimal RPM for an upshift.
// Inputs: Current gear.
// Output: Optimal shift RPM, or 0 if an upshift is not possible.
// Side effects: None.
uint16_t optimalShiftRpm(uint8_t gear);

// Determines whether the vehicle should upshift.
// Inputs: Current RPM and gear.
// Output: True if the shift threshold is reached, false otherwise.
// Side effects: None.
bool shouldUpshift(uint32_t rpm, uint8_t gear);

// Determines the color of each LED based on
//           the current state and time.
// Inputs: Current full state, clock in milliseconds,
//         and LED color array.
// Output: None (void).
// Side effects: Updates the colors array passed by reference.
void determineLedColors(const full_state& state, uint32_t clock,
                        LedColor (&colors)[LED_COUNT]);
