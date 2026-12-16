#include "config.h"
#include "types.h"
#include "engine.h"
#include "src/shared/engine_state.h"
#include "src/shared/link.h"
#include "src/shared/can_frame.h"
#include "src/shared/engine_can.h"
#include "src/shared/uart/uart_can.h"

const uint8_t PIN_POT  = A0;
const uint8_t PIN_UP = 2;
const uint8_t PIN_DOWN = 3;

#define LINK Serial1

EngineState   state       = {0, 1};  // 0 RPM, gear 1
float         rpmExact    = 0.0f;    // keeps fractional RPM between steps
unsigned long lastTick    = 0;       // start of the last engine tick
ShiftInput    shiftInput;
UARTCAN       can(LINK);
bool          txEnabled   = true;    // can be toggled by serial monitor command

// Transmits the current engine state if transmission
//           is enabled and prints simulation data to Serial.
// Inputs:
//   s - current engine state.
//   throttle - normalized throttle value.
// Output: None (void).
// Side effects: Sends a CAN frame when txEnabled is true
//               and writes data to Serial.
void transmitFrame(const EngineState& s, float throttle) {
  if (txEnabled) can.send(encodeEngineState(s));

  Serial.print("rpm:");   Serial.print(s.rpm);
  Serial.print(",gear:");     Serial.print(s.gear * 1000); // multiplying by 1000 for serial plotter visibility 
  Serial.print(",throttle:"); Serial.print(throttle * 1000);
  Serial.print(",tx:");       Serial.println(txEnabled ? 500 : 0);
}

// Reads serial commands to enable or disable
//           CAN transmission.
// Inputs: Serial input (implicit input).
// Output: None (void).
// Side effects: Consumes serial input and modifies txEnabled.
// 0 stops CAN transmission, 1 resume
void readTxCommand() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '0') txEnabled = false;
    if (c == '1') txEnabled = true;
  }
}

// Initializes the simulator and its hardware.
// Inputs: None.
// Output: None (void).
// Side effects: Initializes serial communication, configures
//               button pins, transmits the initial engine
//               state, and initializes lastTick.
void setup() {
  Serial.begin(LINK_BAUD);
  LINK.begin(LINK_BAUD);
  pinMode(PIN_UP, INPUT_PULLUP);
  pinMode(PIN_DOWN, INPUT_PULLUP);

  transmitFrame(state, 0.0f);
  lastTick = millis();
}

// Reads throttle and gear inputs, updates the
//           simulated engine state, and periodically
//           transmits RPM and gear data.
// Inputs: None (reads the clock, potentiometer, buttons,
//         and serial input).
// Output: None (void).
// Side effects: Updates state, rpmExact, lastTick, and
//               shiftInput. May modify txEnabled.
//               Sends CAN frames when enabled and writes
//               data to Serial.
void loop() {
  unsigned long now = millis();
  readTxCommand();

  float throttle = potToThrottle(analogRead(PIN_POT), ADC_MAX);
  bool upPressed   = digitalRead(PIN_UP) == LOW;  // active low
  bool downPressed = digitalRead(PIN_DOWN) == LOW;
  GearShift s = shiftInput.update(upPressed, downPressed, now);

  uint8_t newGear = applyShift(state.gear, s);
  if (newGear != state.gear) {
    rpmExact   = rpmAfterShift(rpmExact, state.gear, newGear);
    state.gear = newGear;
  }

  // Tick: advance the engine, then send CAN frame.
  if (now - lastTick >= CAN_TX_INTERVAL) {
    while (now - lastTick >= CAN_TX_INTERVAL) {
      rpmExact = updateRpm(rpmExact, throttle, state.gear, CAN_TX_INTERVAL / 1000.0f);
      lastTick += CAN_TX_INTERVAL;
    }
    state.rpm = (uint16_t)(rpmExact + 0.5f);
    transmitFrame(state, throttle);
  }
}