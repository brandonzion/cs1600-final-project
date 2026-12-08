#include <cassert>
#include <cstdio>
#include <Arduino.h>
#include <FastLED.h>
#include <WDT.h>
#include "../shared/vehicle.h"
#define Serial1 simulatorSerial
#define setup simulatorSetup
#define loop simulatorLoop
#define can simulatorCan
#include "../simulator/simulator.ino"
#undef Serial1
#undef setup
#undef loop
#undef can
#undef LINK
#define Serial1 indicatorSerial
#define setup indicatorSetup
#define loop indicatorLoop
#define can indicatorCan
void setColors();
#include "../indicator/indicator.ino"
#undef Serial1
#undef setup
#undef loop
#undef can

// checks the led bar
static void assertOutputCount() {
    const bool warning = indicatorState.rpm >= REDLINE_RPM ||
        (indicatorState.mode == NORMAL && shouldUpshift(indicatorState.rpm, indicatorState.gear));
    if (warning) {
        const bool on = (testClock / FLASH_HALF_PERIOD_MS) % 2 == 0;
        for (auto c : leds) {
            assert(c.r == (on ? 255 : 0) && c.g == 0 && c.b == 0);
        }
        return;
    }
    unsigned bar=indicatorState.rpm * LED_COUNT / REDLINE_RPM;
    const int markers[]={13,12,11,10,10,-1};
    int marker=indicatorState.mode==NORMAL ? markers[indicatorState.gear-1] : -1;
    for(unsigned i=0;i<LED_COUNT;++i) {
        bool on=leds[i].r || leds[i].g || leds[i].b;
        assert(on==(i<bar || int(i)==marker));
    }
}

// returns the number of lit pixels in the bar
static unsigned lit() {
    unsigned count=0;
    for(auto c: leds) if(c.r || c.g || c.b) ++count;
    return count;
}

// checks the led bar is all red
static void allRed() { for(auto c: leds) assert(c.r==255 && c.g==0 && c.b==0); }

// simulaes a loop of the indicator and simulator inc internal clock
static void tick(unsigned ms=20) {
    testClock+=ms;
    simulatorLoop();
    indicatorLoop();
    assert(indicatorState.rpm==state.rpm && indicatorState.gear==state.gear);
}

// sends a CAN frame to the indicator and runs the loop once
static void sendState(uint16_t rpm,uint8_t gear) {
    assert(simulatorCan.send(encodeEngineState({rpm,gear})));
    indicatorLoop();
}

// checks full sys startup
static void startup() {
    simulatorSerial.peer=&indicatorSerial;
    simulatorSetup(); indicatorSetup(); indicatorLoop();
    assert(simulatorSerial.baud==115200 && indicatorSerial.baud==115200);
    assert(state.rpm==0 && state.gear==1);
    assert(!indicatorState.activated && !indicatorState.ended);
    assert(indicatorState.mode==NORMAL && lit()==0 && FastLED.shows>=2);
    assert(WDT.requested==1000 && WDT.feeds==1); // API calls only, no hardware reset claim.
}

// pot -> engine -> comm frame -> indicator -> LEDs
static void acceleration_and_deceleration() {
    testPot=1023;
    tick();
    assert(state.rpm>0 && indicatorState.activated);
    for(int i=0;i<100;++i) tick();
    auto high=state.rpm;
    assert(high>4000);
    assertOutputCount();
    testPot=0;
    for(int i=0;i<50;++i) tick();
    assert(state.rpm<high && state.rpm>0);
    assertOutputCount();
    for(int i=0;i<250;++i) tick();
    assert(state.rpm==0 && indicatorState.rpm==0 && indicatorState.activated);
}

// changing pot value changes the RPM and the indicator output
static void potentiometer_integration() {
    const int inputs[]={0,512,1023};
    const uint16_t expected[]={970,1015,1060};
    for(int i=0;i<3;++i) {
        rpmExact=1000; state.rpm=1000; state.gear=1;
        testPot=inputs[i]; lastTick=testClock;
        tick();
        assert(state.rpm==expected[i] && indicatorState.rpm==expected[i]);
        assertOutputCount();
    }
}

// checks active low pin mapping and shifting/gear ratio affects the RPM and transmitted gear
static void shifts_and_boundaries() {
    testPot=0;
    rpmExact=5000; state.rpm=5000;
    testPins[PIN_UP]=LOW; 
    tick(); 
    tick(31);
    assert(state.gear==2 && state.rpm<4000);
    testPins[PIN_UP]=HIGH; 
    tick(); 
    tick(31);
    testPins[PIN_DOWN]=LOW; 
    tick(); 
    tick(31);
    assert(state.gear==1 && state.rpm>4000);
    testPins[PIN_DOWN]=HIGH; 
    tick(); 
    tick(31);
    testPins[PIN_DOWN]=LOW; 
    tick(); 
    tick(31);
    assert(state.gear==1);
    testPins[PIN_DOWN]=HIGH; 
    tick(); 
    tick(31);
    for(int i=0;i<7;++i) {
        testPins[PIN_UP]=LOW; 
        tick(); 
        tick(31);
        testPins[PIN_UP]=HIGH; 
        tick(); 
        tick(31);
    }
    assert(state.gear==NUM_GEARS);
}

static void settleModeButton(int level) {
    testSetPin(BUTTON_PIN, level);
    indicatorLoop();
    testClock += BUTTON_DEBOUNCE_MS;
    indicatorLoop();
}

// checks the optimal shift marker and mode affecting optimal shift marker
static void mode_and_shift_marker() {
    const int markers[]={13,12,11,10,10,-1};
    for(uint8_t gear=1;gear<=NUM_GEARS;++gear) {
        sendState(0,gear);
        assert(lit()==unsigned(gear==NUM_GEARS ? 0 : 1));
        if(markers[gear-1]>=0) assert(leds[markers[gear-1]].g==255);
        settleModeButton(LOW);
        assert(indicatorState.mode==RACE && lit()==0);
        indicatorLoop(); assert(indicatorState.mode==RACE); // held
        settleModeButton(HIGH);
        settleModeButton(LOW);
        assert(indicatorState.mode==NORMAL);
        settleModeButton(HIGH);
    }
}

// mode button integration, debounce, and mode switching
static void mode_interrupt_debounce() {
    assert(indicatorState.mode == NORMAL);
    testSetPin(BUTTON_PIN, LOW);
    assert(modeButtonChanged && indicatorState.mode == NORMAL);
    indicatorLoop();
    for (int i=0; i<4; ++i) {
        testClock += 5;
        testSetPin(BUTTON_PIN, i%2 == 0 ? HIGH : LOW);
        indicatorLoop();
        assert(indicatorState.mode == NORMAL);
    }
    testClock += BUTTON_DEBOUNCE_MS-1; 
    indicatorLoop();
    assert(indicatorState.mode == NORMAL);
    ++testClock; 
    indicatorLoop();
    assert(indicatorState.mode == RACE);
    testClock += 100; 
    indicatorLoop(); 
    assert(indicatorState.mode == RACE);
    testSetPin(BUTTON_PIN, HIGH); 
    indicatorLoop();
    testClock += 5; 
    testSetPin(BUTTON_PIN, LOW); 
    indicatorLoop();
    testClock += 5; 
    settleModeButton(HIGH);
    assert(indicatorState.mode == RACE);
    settleModeButton(LOW); 
    assert(indicatorState.mode == NORMAL);
    settleModeButton(HIGH);
}

// redlining, can timeout and recovery, and WDT refreshing
static void redline_timeout_recovery() {
    state.gear=1; rpmExact=6900; testPot=1023;
    for(int i=0;i<10;++i) tick();
    assert(state.rpm==REDLINE_RPM);
    for(int mode=0;mode<2;++mode) {
        if (mode) { 
            settleModeButton(LOW);
            settleModeButton(HIGH);
        }
        assert(indicatorState.mode==mode);
        testClock=((testClock/500)+1)*500;
        indicatorLoop(); 
        allRed();
        testClock+=250; 
        indicatorLoop(); 
        assert(lit()==0);
        auto last=indicatorState.savedClock;
        auto feeds=WDT.feeds;
        testClock=last+29999; 
        indicatorLoop(); 
        assert(!indicatorState.ended);
        testClock=last+30000; 
        indicatorLoop(); 
        assert(indicatorState.ended && lit()==0);
        assert(WDT.feeds>feeds); // loop still feeds WDT during CAN silence.
        testClock+=1; 
        sendState(840,3);
        assert(!indicatorState.ended && indicatorState.activated && indicatorState.mode==mode);
        assert(indicatorState.rpm==840 && indicatorState.gear==3 && lit()>0);
        sendState(7000,1);
    }
}

// partial packets, corrupt checksum, back-to-back packets, decoder rejection, DLC extremes, 
// identifier limits, and send frequency
static void transport_integration() {
    Stream port; UARTCAN transport(port);
    for(uint8_t dlc: {uint8_t(0),uint8_t(8)}) {
        CANFrame in={}; in.id=0x7ff; in.dlc=dlc;
        for(int i=0;i<dlc;++i) in.data[i]=uint8_t(i+1);
        assert(transport.send(in));
        auto bytes=port.written; port.written.clear();
        port.rx.push_back(bytes[0]); CANFrame out={}; assert(!transport.receive(out));
        port.rx.insert(port.rx.end(),bytes.begin()+1,bytes.end());
        assert(transport.receive(out) && out.id==in.id && out.dlc==dlc);
        for(int i=0;i<dlc;++i) assert(out.data[i]==in.data[i]);
    }
    CANFrame invalid={}; invalid.id=0x800; assert(!transport.send(invalid));
    invalid.extended=true; invalid.id=0x20000000; assert(!transport.send(invalid));
    invalid.id=0x1fffffff; assert(transport.send(invalid)); port.written.clear();
    invalid.dlc=9; assert(!transport.send(invalid));
    auto frame=encodeEngineState({1234,4}); assert(transport.send(frame));
    const std::vector<uint8_t> expected={0xaa,0,0,1,0,0,3,4,0xd2,4,0xd0};
    assert(port.written==expected);
    auto bytes=port.written; bytes.back()^=1;
    port.rx.insert(port.rx.end(),bytes.begin(),bytes.end());
    CANFrame out={}; assert(!transport.receive(out));
    port.rx.insert(port.rx.end(),port.written.begin(),port.written.end());
    port.rx.insert(port.rx.end(),port.written.begin(),port.written.end());
    assert(transport.receive(out)); EngineState decoded={};
    assert(decodeEngineState(out,decoded) && decoded.rpm==1234 && decoded.gear==4);
    assert(transport.receive(out) && !transport.receive(out));
    out.id=0x101; assert(!decodeEngineState(out,decoded));
    out=frame; out.dlc=2; assert(!decodeEngineState(out,decoded));
    auto old=indicatorState; assert(simulatorCan.send(out)); indicatorLoop();
    assert(indicatorState.rpm==old.rpm && indicatorState.savedClock==old.savedClock);
    simulatorSerial.written.clear(); lastTick=testClock;
    testClock+=19; simulatorLoop(); assert(simulatorSerial.written.empty());
    ++testClock; simulatorLoop(); assert(simulatorSerial.written.size()==11);
}
int main() {
    startup(); acceleration_and_deceleration(); potentiometer_integration();
    shifts_and_boundaries();
    mode_and_shift_marker(); mode_interrupt_debounce(); redline_timeout_recovery(); transport_integration();
    std::puts("all mock hardware tests passed");
}
