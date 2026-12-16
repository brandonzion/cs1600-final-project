#include "lighting.h"
#include "src/shared/vehicle.h"

// Calculates the optimal RPM for shifting
//           from the current gear to the next gear.
// Inputs: gear - current vehicle gear.
// Output: Optimal shift RPM, or 0 if shifting is not possible.
// Side effects: None.
uint16_t optimalShiftRpm(uint8_t gear) {
    if (gear < 1 || gear >= NUM_GEARS) return 0;
    const float required = 2300.0f * GEAR_RATIOS[gear - 1] / GEAR_RATIOS[gear];
    uint32_t threshold = uint32_t(required + 0.999f);
    if (threshold > REDLINE_RPM) threshold = REDLINE_RPM;
    return uint16_t(threshold);
}


// Determines whether the vehicle should upshift.
// Inputs:
//   rpm - current engine RPM.
//   gear - current vehicle gear.
// Output: True if the optimal shift RPM has been reached;
//         false otherwise.
// Side effects: None.
bool shouldUpshift(uint32_t rpm, uint8_t gear) {
    const uint16_t threshold = optimalShiftRpm(gear);
    return threshold != 0 && rpm >= threshold;
}


// Determines the color of an LED based on its
//           position along the strip.
//           Blue -> Cyan -> Green -> Yellow -> Red.
// Inputs: index - position of the LED in the strip.
// Output: RGB color of the LED.
// Side effects: None.
static LedColor ledColor(uint16_t index) {
    const uint16_t position = uint32_t(index) * 1020 / (LED_COUNT - 1);
    if (position < 255) return {0, uint8_t(position), 255};
    if (position < 510) return {0, 255, uint8_t(510 - position)};
    if (position < 765) return {uint8_t(position - 510), 255, 0};
    return {255, uint8_t(1020 - position), 0};
}


// Determines the LED colors based on the current
//           state, RPM, gear, operating mode, and clock.
// Inputs:
//   state - current full state of the indicator.
//   clock - current time in milliseconds.
//   colors - array storing the RGB values of the LEDs.
// Output: None (void).
// Side effects: Modifies the colors array passed by reference.
//               Does not directly interact with hardware.
void determineLedColors(const full_state& state, uint32_t clock,
                        LedColor (&colors)[LED_COUNT]) {

    // Turn all LEDs off initially.
    for (auto& color : colors) color = {0, 0, 0};

    // Keep LEDs off in INIT_IDLE and END.
    if (state.ended || !state.activated) return;

    // Flash at redline in both modes, or at the optimal shift RPM in NORMAL mode.
    const bool flash = state.rpm >= REDLINE_RPM || (state.mode == NORMAL && shouldUpshift(state.rpm, state.gear));

    if (flash) {
        if ((clock / FLASH_HALF_PERIOD_MS) % 2 == 0) {
            for (auto& color : colors) color = {255, 0, 0};
        }
        return;
    }

    // Determine the number of illuminated LEDs proportional to the current RPM.
    uint32_t lit = state.rpm * LED_COUNT / REDLINE_RPM;
    if (lit > LED_COUNT) lit = LED_COUNT;
    for (uint16_t i = 0; i < lit; ++i) colors[i] = ledColor(i);

    // Display the optimal shift point as a green LED in NORMAL mode.
    const uint16_t threshold = optimalShiftRpm(state.gear);
    if (state.mode == NORMAL && threshold != 0) {
        const uint16_t marker = (uint32_t(threshold) * LED_COUNT - 1) / REDLINE_RPM;
        colors[marker] = {0, 255, 0};
    }
}
