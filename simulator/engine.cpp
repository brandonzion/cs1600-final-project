#include "engine.h"
#include "config.h"
#include "src/shared/vehicle.h"
#include "types.h"

// Limits RPM to the supported engine range.
// Inputs: rpm - engine RPM.
// Output: RPM clamped to [0, REDLINE_RPM].
// Side effects: None.
static float clampRpm(float rpm) {
  if (rpm < 0.0f) return 0.0f;
  if (rpm > (float)REDLINE_RPM) {
     return (float)REDLINE_RPM;
  }
  return rpm;
}

// Looks up the gear ratio after limiting the gear to its valid range.
// Inputs: gear - requested gear.
// Output: Gear ratio for the bounded gear.
// Side effects: None.
static float ratioOf(uint8_t gear) {
  if (gear < 1) gear = 1;
  if (gear > NUM_GEARS) gear = NUM_GEARS;
  return GEAR_RATIOS[gear - 1];
}

// Converts a potentiometer reading to normalized throttle, applying the deadzone.
// Inputs: raw - ADC reading; adcMax - positive maximum ADC reading.
// Output: Throttle between 0 and 1.
// Side effects: None.
float potToThrottle(int raw, int adcMax) {
  if (raw < 0) raw = 0;
  if (raw > adcMax) raw = adcMax;
  float t = (float)raw / (float)adcMax;
  return t < THROTTLE_DEADZONE ? 0.0f : t;
}

// Mimics acceleration based on gear ratios in actual cars
// Behavior: Calculates the acceleration factor relative to first gear.
// Inputs: gear - current gear.
// Output: Ratio of the current gear ratio to the first gear ratio.
// Side effects: None.
static float gearAcceleration(uint8_t gear) {
  return ratioOf(gear) / ratioOf(1);
}

// Advances engine RPM by one simulation time step.
// Inputs: rpm - current RPM; throttle - normalized throttle; gear - current gear; dtSec - elapsed seconds.
// Output: Updated RPM clamped to the supported range.
// Side effects: None.
float updateRpm(float rpm, float throttle, uint8_t gear, float dtSec) {
  float climbRate = MAX_ACCEL_RPM_PER_S * gearAcceleration(gear);  // RPM/s at full throttle
  float dropRate  = ENGINE_BRAKE_RPM_PER_S;                // RPM/s with foot off

  float gained = throttle          * climbRate * dtSec;
  float lost   = (1.0f - throttle) * dropRate  * dtSec;

  return clampRpm(rpm + gained - lost);
}

// Adjusts engine RPM according to the change in gear ratio.
// Inputs: rpm - current RPM; fromGear - original gear; toGear - new gear.
// Output: Adjusted RPM clamped to the supported range.
// Side effects: None.
float rpmAfterShift(float rpm, uint8_t fromGear, uint8_t toGear) {
  return clampRpm(rpm * ratioOf(toGear) / ratioOf(fromGear));
}

// Applies a requested gear change within the supported gear range.
// Inputs: gear - current gear; s - requested shift.
// Output: New gear, or the original gear if no shift is allowed.
// Side effects: None.
uint8_t applyShift(uint8_t gear, GearShift s) {
  if (s == GearShift::UPSHIFT && gear < NUM_GEARS) return gear + 1;
  if (s == GearShift::DOWNSHIFT && gear > 1)       return gear - 1;
  return gear;  // NONE, or shifting past a limit
}

// Debounces both shift buttons and emits a shift only on a stable single-button press from idle.
// Inputs: upPressed and downPressed - raw pressed levels; now - current time in milliseconds.
// Output: UPSHIFT, DOWNSHIFT, or NONE.
// Side effects: Updates raw and stable button levels and the last raw change timestamp.
GearShift ShiftInput::update(bool upPressed, bool downPressed, unsigned long now) {
  // Raw input change: restart the debounce interval without emitting a shift.
  if (upPressed != rawUp_ || downPressed != rawDown_) {
    rawUp_         = upPressed;
    rawDown_       = downPressed;
    lastRawChange_ = now;
    return GearShift::NONE;
  }
  if (now - lastRawChange_ < DEBOUNCE_MS) return GearShift::NONE;  // still settling
  if (upPressed == stableUp_ && downPressed == stableDown_) return GearShift::NONE;

  // Accept a changed stable button combination after the debounce interval.
  bool wasIdle = !stableUp_ && !stableDown_;
  stableUp_    = upPressed;
  stableDown_  = downPressed;
 
  // A new shift requires the previous stable combination to be idle.
  if (!wasIdle) return GearShift::NONE;
  if (upPressed && !downPressed) {
    return GearShift::UPSHIFT;
  }
  if (downPressed && !upPressed) {
    return GearShift::DOWNSHIFT;
  }
  return GearShift::NONE;
}
