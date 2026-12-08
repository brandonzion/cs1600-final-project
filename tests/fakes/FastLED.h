#pragma once
#include <cstdint>
struct CRGB { uint8_t r=0,g=0,b=0; };
constexpr int WS2812=1, GRB=1;

// basic mock of FastLED library
struct FakeFastLED {
    CRGB* pixels=nullptr;
    int count=0, shows=0;
    template<int Chip,int Pin,int Order> void addLeds(CRGB* p,int n) { pixels=p; count=n; }
    void setBrightness(int) {}
    void show() { ++shows; }
};
inline FakeFastLED FastLED;
