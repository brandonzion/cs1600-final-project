#include <WDT.h>
#include <FastLED.h>
#include "state_machine.h"
#include "lighting.h"

#define DATA_PIN 4
#define BUTTON_PIN 5
full_state indicatorState;
LedColor LedColors[LED_COUNT];
CRGB leds[LED_COUNT];

void setup() {
    Serial.begin(115200);
    indicatorState.savedClock = millis();
    FastLED.addLeds<WS2812,DATA_PIN,RGB>(leds,LED_COUNT);
    FastLED.setBrightness(84);
    determineLedColors(indicatorState, millis(), LedColors);
    setColors(); // set LEDs to off at start
    pinMode(BUTTON_PIN, INPUT_PULLUP); // active low
    if (!WDT.begin(20)) Serial.println("Watchdog initialization failed");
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

    // TODO: the CAN frame stuff
    const bool newCanFrame = false;
    const uint32_t receivedRPM = 0;
    const uint8_t receivedGear = 1;

    indicatorState = updateSM(indicatorState, newCanFrame, receivedRPM,
                              receivedGear, pressed, now);
    determineLedColors(indicatorState, now, LedColors);
    setColors();

    WDT.refresh();
}
