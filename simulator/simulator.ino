#include "config.h"
#include "types.h"
#include "engine.h"
#include "src/shared/engine_state.h"
#include "src/shared/link.h"
#include "src/shared/can_frame.h"
#include "src/shared/engine_can.h"
// UART basic
// #include "src/shared/uart/uart_can.h"

// UART capstone, comment the above line and uncomment the below line 
// to use the capstone UART implementation
#include "src/shared/capstone/uart_bitstream.h"

const uint8_t PIN_POT  = A0;
const uint8_t PIN_UP = 2;
const uint8_t PIN_DOWN = 3;

#define LINK Serial1

EngineState   state       = {0, 1};  // 0 RPM, gear 1
float         rpmExact    = 0.0f;    // keeps fractional RPM between steps
unsigned long lastTick    = 0;       // start of the last engine tick
ShiftInput    shiftInput;
// UART basic
// UARTCAN       can(LINK);

// UART capstone, comment the above line and uncomment the below line 
// to use the capstone UART implementation
UARTBitstream can(LINK);

bool          txEnabled   = true;    // can be toggled by serial monitor command

void transmitFrame(const EngineState& s, float throttle) {
  if (txEnabled) can.send(encodeEngineState(s));

  Serial.print("rpm:");   Serial.print(s.rpm);
  Serial.print(",gear:");     Serial.print(s.gear * 1000); // multiplying by 1000 for serial plotter visibility 
  Serial.print(",throttle:"); Serial.print(throttle * 1000);
  Serial.print(",tx:");       Serial.println(txEnabled ? 500 : 0);
}

// 0 stops CAN transmission, 1 resume
void readTxCommand() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '0') txEnabled = false;
    if (c == '1') txEnabled = true;
  }
}

void setup() {
  Serial.begin(LINK_BAUD);
  LINK.begin(LINK_BAUD);
  pinMode(PIN_UP, INPUT_PULLUP);
  pinMode(PIN_DOWN, INPUT_PULLUP);

  transmitFrame(state, 0.0f);
  lastTick = millis();
}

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
