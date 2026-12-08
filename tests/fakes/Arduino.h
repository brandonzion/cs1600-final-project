#pragma once
#include <cstdint>
#include <cstddef>
#include <deque>
#include <array>
#include <vector>
using byte = uint8_t;
constexpr int LOW=0, HIGH=1, INPUT_PULLUP=2, INPUT=0, A0=14;
// mock arduino's clock
inline uint32_t testClock=0;

// fake pins stuff
inline std::array<int,32> testPins{};
inline int testPot=0;
inline unsigned long millis() { return testClock; }
inline void pinMode(int pin, int mode) { if(mode==INPUT_PULLUP) testPins[pin]=HIGH; }
inline int digitalRead(int pin) { return testPins[pin]; }
inline int analogRead(int) { return testPot; }

// interrupts
constexpr int CHANGE = 3;
inline std::array<void (*)(), 32> testInterruptHandlers{};
inline bool testInterruptsEnabled = true;
inline int digitalPinToInterrupt(int pin) { return pin; }
inline void attachInterrupt(int pin, void (*handler)(), int) {
    testInterruptHandlers[pin] = handler;
}
inline void noInterrupts() { testInterruptsEnabled = false; }
inline void interrupts() { testInterruptsEnabled = true; }
inline void testSetPin(int pin, int level) {
    const bool changed = testPins[pin] != level;
    testPins[pin] = level;
    if (changed && testInterruptsEnabled && testInterruptHandlers[pin]) {
        testInterruptHandlers[pin]();
    }
}

// a mockclass to rep serial comms where write() writes to peer (the other mock arduino) rx
class Stream {
public:
    std::deque<uint8_t> rx;
    std::vector<uint8_t> written;
    Stream* peer=nullptr;

    unsigned long baud=0;
    void begin(unsigned long value) { baud=value; }
    int available() { return int(rx.size()); }
    int read() { if(rx.empty()) return -1; int b=rx.front(); rx.pop_front(); return b; }
    size_t write(const uint8_t* bytes, size_t count) {
        written.insert(written.end(), bytes, bytes+count);
        if(peer) peer->rx.insert(peer->rx.end(),bytes,bytes+count);
        return count;
    }

    // fake printingf 
    template<class T> void print(T) {}
    template<class T> void println(T) {}
};
inline Stream Serial, simulatorSerial, indicatorSerial;
