#include "types.h"

// Converts pot value to throttle value
// Converts a potentiometer reading to normalized throttle, applying the deadzone.
// Inputs: raw - ADC reading; adcMax - positive maximum ADC reading.
// Output: Throttle between 0 and 1.
// Side effects: None.
float potToThrottle(int raw, int adcMax);

// Advance the engine one time step
// Advances engine RPM by one simulation time step.
// Inputs: rpm - current RPM; throttle - normalized throttle; gear - current gear; dtSec - elapsed seconds.
// Output: Updated RPM clamped to the supported range.
// Side effects: None.
float updateRpm(float rpm, float throttle, uint8_t gear, float dtSec);

// RPM after a shift
// newRpm = rpm * ratio[to] / ratio[from], clamped to [0, REDLINE].
// Behavior: Adjusts engine RPM according to the change in gear ratio.
// Inputs: rpm - current RPM; fromGear - original gear; toGear - new gear.
// Output: Adjusted RPM clamped to the supported range.
// Side effects: None.
float rpmAfterShift(float rpm, uint8_t fromGear, uint8_t toGear);

// Applies a requested gear change within the supported gear range.
// Inputs: gear - current gear; s - requested shift.
// Output: New gear, or the original gear if no shift is allowed.
// Side effects: None.
uint8_t applyShift(uint8_t gear, GearShift s);

// Turns raw button presses into at most one shift per press.
class ShiftInput {
public:
  // Debounces both shift buttons and emits a shift only on a stable single-button press from idle.
  // Inputs: upPressed and downPressed - raw pressed levels; now - current time in milliseconds.
  // Output: UPSHIFT, DOWNSHIFT, or NONE.
  // Side effects: Updates raw and stable button levels and the last raw change timestamp.
  GearShift update(bool upPressed, bool downPressed, unsigned long now);

private:
  bool          stableUp_      = false;  // debounced levels
  bool          stableDown_    = false;
  bool          rawUp_         = false;  // last raw levels seen
  bool          rawDown_       = false;
  unsigned long lastRawChange_ = 0;      // when either raw level last changed
};
