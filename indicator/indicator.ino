#include <WDT.h>
#include <FastLED.h>
#include "state_machine.h"
#include "lighting.h"
#include "src/shared/link.h"
#include "src/shared/can_frame.h"
#include "src/shared/uart/uart_can.h"

#define DATA_PIN 4
#define BUTTON_PIN 5
#define LINK Serial1

UARTCAN can(LINK);
full_state indicatorState;
LedColor LedColors[LED_COUNT];
CRGB leds[LED_COUNT];

void setColors();

void setup() {
    Serial.begin(LINK_BAUD);
    LINK.begin(LINK_BAUD);
    indicatorState.savedClock = millis();
    FastLED.addLeds<WS2812,DATA_PIN,GRB>(leds,LED_COUNT);
    FastLED.setBrightness(84);
    determineLedColors(indicatorState, millis(), LedColors);
    setColors(); // set LEDs to off at start
    pinMode(BUTTON_PIN, INPUT_PULLUP); // active low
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
    const bool pressed = digitalRead(BUTTON_PIN) == LOW;

    bool newCanFrame = false;
    EngineState received = {0, 1};
    CANFrame frame;
    while (can.receive(frame)) {
        if (decodeEngineState(frame, received)) newCanFrame = true;
    }

    indicatorState = updateSM(indicatorState, newCanFrame, received.rpm,
                              received.gear, pressed, now);
    determineLedColors(indicatorState, now, LedColors);
    setColors();

    WDT.refresh();
}
