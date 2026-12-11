#include <WDT.h>
#include <FastLED.h>
#include "state_machine.h"
#include "lighting.h"
#include "src/shared/link.h"
#include "src/shared/vehicle.h"
#include "src/shared/can_frame.h"
#include "src/shared/engine_can.h"
// UART basic 
// #include "src/shared/uart/uart_can.h"
// UART capstone
#include "src/shared/capstone/uart_bitstream.h"

#define DATA_PIN 4
#define BUTTON_PIN 3
#define LINK Serial1

// UART basic
// UARTCAN can(LINK);
// UART capstone
UARTBitstream can(LINK);
full_state indicatorState;
LedColor LedColors[LED_COUNT];
CRGB leds[LED_COUNT];

constexpr uint32_t BUTTON_DEBOUNCE_MS = 30;
volatile bool modeButtonChanged = false;
bool rawPressed = false;
bool pressed = false;
uint32_t modeButtonChangedAt = 0;

void modeButtonISR() {
    modeButtonChanged = true;
}

void setColors();


void setup() {
    Serial.begin(LINK_BAUD);
    LINK.begin(LINK_BAUD);
    indicatorState.savedClock = millis();
    FastLED.addLeds<WS2812,DATA_PIN,GRB>(leds,LED_COUNT);
    FastLED.setBrightness(10);
    determineLedColors(indicatorState, millis(), LedColors);
    setColors(); // set LEDs to off at start
    pinMode(BUTTON_PIN, INPUT_PULLUP); // active low
    rawPressed = digitalRead(BUTTON_PIN) == LOW;
    modeButtonChangedAt = millis();
    attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), modeButtonISR, CHANGE);
    if (!WDT.begin(1000)) Serial.println("Watchdog initialization failed");
}

void setColors() {
    for (int i = 0; i < LED_COUNT; i++) {
        leds[i].r = LedColors[i].r;
        leds[i].g = LedColors[i].g;
        leds[i].b = LedColors[i].b;
    }
    FastLED.show();
}

void loop() {
    const uint32_t now = millis();
    noInterrupts();
    const bool changed = modeButtonChanged;
    modeButtonChanged = false;
    interrupts();

    // debounce
    if (changed) {
        rawPressed = digitalRead(BUTTON_PIN) == LOW;
        modeButtonChangedAt = now;
    }
    if (uint32_t(now - modeButtonChangedAt) >= BUTTON_DEBOUNCE_MS) {
        pressed = rawPressed;
    }

    bool newCanFrame = false;
    EngineState received = {0, 1};
    CANFrame frame;
    while (can.receive(frame)) {
        if (decodeEngineState(frame, received)) newCanFrame = true;
    }

    const full_state before = indicatorState;
    indicatorState = updateSM(indicatorState, newCanFrame, received.rpm,
                              received.gear, pressed, now);
    if (newCanFrame && received.rpm <= REDLINE_RPM &&
        received.gear >= 1 && received.gear <= NUM_GEARS) {
        Serial.print(now);
        Serial.print(" ms, RPM: ");
        Serial.print(indicatorState.rpm);
        Serial.print(", Gear: ");
        Serial.print(indicatorState.gear);
        Serial.print(", Mode: ");                
        Serial.print(indicatorState.mode == NORMAL ? "NORMAL" : "RACE");  
        Serial.print(", END: ");                 
        Serial.println(indicatorState.ended); 

    }
      if (indicatorState.mode != before.mode) {
        Serial.print(now);
        Serial.print(" ms, mode changed to ");
        Serial.println(indicatorState.mode == NORMAL ? "NORMAL" : "RACE");
    }
    if (indicatorState.ended != before.ended) {
        Serial.print(now);
        Serial.println(indicatorState.ended ? " ms, END entered" : " ms, END exited");
    }

    determineLedColors(indicatorState, now, LedColors);
    setColors();

    WDT.refresh();
}
