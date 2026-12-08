// c++ -std=c++11 -Wall -Wextra indicator/state_machine.cpp indicator/lighting.cpp \indicator/test/test_indicator.cpp -o /tmp/test_indicator && /tmp/test_indicator
#include "../lighting.h"
#include "../src/shared/vehicle.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

static bool black(LedColor c) { return c.r == 0 && c.g == 0 && c.b == 0; }

static void assertAllOff(const LedColor (&colors)[LED_COUNT]) {
    for (auto c : colors) assert(black(c));
}

static void assertAllRed(const LedColor (&colors)[LED_COUNT]) {
    for (auto c : colors) assert(c.r == 255 && c.g == 0 && c.b == 0);
}

static full_state activeState(indicator_mode mode = NORMAL) {
    full_state state;
    state.mode = mode;
    return updateSM(state, true, 1000, 1, false, 0);
}

// check idle behavior
static void test_idle() {
    full_state state;
    LedColor colors[LED_COUNT];
    assert(state.mode == NORMAL && state.rpm == 0 && state.gear == 1);
    assert(!state.activated && !state.ended);
    determineLedColors(state, 0, colors);
    assertAllOff(colors);

    state = updateSM(state, true, 0, 1, false, 10);
    assert(!state.activated && state.savedClock == 10);
    state = updateSM(state, false, 0, 1, true, 11);
    assert(state.mode == RACE);
    determineLedColors(state, 11, colors);
    assertAllOff(colors); // switching modes doesn't move us out of idle
}

// check we can activate sm
static void test_activation() {
    full_state rpmChanged = updateSM(full_state{}, true, 500, 1, false, 20);
    assert(rpmChanged.activated && rpmChanged.rpm == 500);
    full_state gearChanged = updateSM(full_state{}, true, 0, 2, false, 20);
    assert(gearChanged.activated && gearChanged.gear == 2);

    rpmChanged = updateSM(rpmChanged, true, 0, 1, false, 30);
    assert(rpmChanged.activated && rpmChanged.rpm == 0);
}

// check mode button toggles
static void test_mode_button() {
    full_state state = activeState();
    state = updateSM(state, false, 0, 1, true, 1);
    assert(state.mode == RACE);
    state = updateSM(state, false, 0, 1, true, 2);
    assert(state.mode == RACE); // check if we hold button, only one mode switch
    state = updateSM(state, false, 0, 1, false, 3);
    state = updateSM(state, false, 0, 1, true, 4);
    assert(state.mode == NORMAL);

    state = updateSM(state, false, 0, 1, false, DATA_TIMEOUT_MS);
    assert(state.ended);
    state = updateSM(state, false, 0, 1, true, DATA_TIMEOUT_MS + 1);
    assert(state.ended && state.mode == RACE);
}


// check CAN timeout after 30s
static void test_can_timeout() {
    for (int mode = NORMAL; mode <= RACE; ++mode) {
        full_state state = activeState(static_cast<indicator_mode>(mode));
        state = updateSM(state, true, REDLINE_RPM, 2, false, 100);
        state = updateSM(state, false, 0, 1, false, 30099);
        assert(!state.ended);
        state = updateSM(state, false, 0, 1, false, 30100);
        assert(state.ended && state.mode == mode);
        assert(state.rpm == REDLINE_RPM && state.gear == 2);
        LedColor colors[LED_COUNT];
        determineLedColors(state, 30500, colors); // Otherwise a red flash phase.
        assertAllOff(colors);
    }
}

// makes sure only valid CAN updates and refreshes timeout
static void test_timeout_CAN_refresh() {
    full_state state = activeState();
    state = updateSM(state, true, 1000, 1, false, 29999);
    assert(state.savedClock == 29999 && !state.ended);
    state = updateSM(state, false, 2000, 2, false, 30000);
    state = updateSM(state, true, REDLINE_RPM + 1, 2, false, 30001);
    state = updateSM(state, true, 2000, 0, false, 30002);
    state = updateSM(state, true, 2000, NUM_GEARS + 1, false, 30003);
    assert(state.savedClock == 29999 && state.rpm == 1000 && state.gear == 1);
    state = updateSM(state, false, 0, 1, false, 59998);
    assert(!state.ended);
    state = updateSM(state, false, 0, 1, false, 59999);
    assert(state.ended);
}

// check we can recover out of END state
// note: the nested changed loop makes sure that we can recover on any valid
// CAN frame whether or not it's new gear/rpms
static void test_end_recovery() {
    for (int mode = NORMAL; mode <= RACE; ++mode) {
        for (int changed = 0; changed <= 1; ++changed) {
            full_state state = activeState(static_cast<indicator_mode>(mode));
            state = updateSM(state, false, 0, 1, false, DATA_TIMEOUT_MS);
            assert(state.ended);
            state = updateSM(state, true, 1000 + changed * 500,
                             1 + changed, false, DATA_TIMEOUT_MS + 1);
            assert(!state.ended && state.activated && state.mode == mode);
            assert(state.rpm == uint32_t(1000 + changed * 500));
            assert(state.gear == 1 + changed);
            assert(state.savedClock == DATA_TIMEOUT_MS + 1);
            LedColor colors[LED_COUNT];
            determineLedColors(state, DATA_TIMEOUT_MS + 1, colors);
            assert(!black(colors[0]));
        }
    }
    full_state state = activeState();
    state = updateSM(state, true, 1000, 1, false, DATA_TIMEOUT_MS);
    assert(!state.ended && state.savedClock == DATA_TIMEOUT_MS);
}

// check startup CAN timeout
static void test_startup_timeout() {
    full_state state;
    state.savedClock = 100; // setup() starts the timer at the current clock.
    state = updateSM(state, false, 0, 1, false, 30099);
    assert(!state.ended && !state.activated);
    state = updateSM(state, false, 0, 1, false, 30100);
    assert(state.ended);
    state = updateSM(state, true, 0, 1, false, 30101);
    assert(!state.ended && state.activated && state.mode == NORMAL);
}

// check leds ramp up w rpm and flash with redline
static void test_led_scale() {
    full_state state = activeState(RACE);
    LedColor colors[LED_COUNT];
    const uint32_t rpms[] = {0, 279, 280, 559, 560, 6999};
    const unsigned counts[] = {0, 0, 1, 1, 2, 24};
    for (unsigned n = 0; n < sizeof(rpms) / sizeof(rpms[0]); ++n) {
        state.rpm = rpms[n];
        determineLedColors(state, 0, colors);
        for (unsigned i = 0; i < LED_COUNT; ++i) {
            assert(black(colors[i]) == (i >= counts[n]));
        }
    }
    for (int mode = NORMAL; mode <= RACE; ++mode) {
        state.mode = static_cast<indicator_mode>(mode);
        state.rpm = REDLINE_RPM;
        determineLedColors(state, 249, colors);
        assertAllRed(colors);
        determineLedColors(state, 250, colors);
        assertAllOff(colors);
        determineLedColors(state, 500, colors);
        assertAllRed(colors);
    }
}

// Expected RGB values  got oyhrt tests
static const LedColor EXPECTED_GRADIENT[25] = {
    {0, 0, 255},
    {0, 42, 255},
    {0, 85, 255},
    {0, 127, 255},
    {0, 170, 255},
    {0, 212, 255},
    {0, 255, 255},
    {0, 255, 213},
    {0, 255, 170},
    {0, 255, 128},
    {0, 255, 85},
    {0, 255, 43},
    {0, 255, 0},
    {42, 255, 0},
    {85, 255, 0},
    {127, 255, 0},
    {170, 255, 0},
    {212, 255, 0},
    {255, 255, 0},
    {255, 213, 0},
    {255, 170, 0},
    {255, 128, 0},
    {255, 85, 0},
    {255, 43, 0},
    {255, 0, 0},
};

static void assertColor(LedColor actual, LedColor expected) {
    assert(actual.r == expected.r && actual.g == expected.g && actual.b == expected.b);
}

// Ccheck led strip match expected colors
static void assertStrip(const LedColor (&colors)[LED_COUNT], unsigned lit, int marker = -1) {
    for (unsigned i = 0; i < LED_COUNT; ++i) {
        if (int(i) == marker) assertColor(colors[i], {0, 255, 0});
        else if (i < lit) assertColor(colors[i], EXPECTED_GRADIENT[i]);
        else assertColor(colors[i], {0, 0, 0});
    }
}

// check rpm thresholds
static void test_led_thresholds() {
    full_state state = activeState(RACE);
    LedColor colors[LED_COUNT];
    for (unsigned step = 1; step <= LED_COUNT; ++step) {
        const uint32_t threshold = (step * REDLINE_RPM + LED_COUNT - 1) / LED_COUNT;
        for (int offset = -1; offset <= 1; ++offset) {
            state.rpm = uint32_t(int(threshold) + offset);
            determineLedColors(state, 0, colors);
            const int lit = offset < 0 ? step - 1 : step;
            if (state.rpm >= REDLINE_RPM) assertAllRed(colors);
            else assertStrip(colors, lit);
        }
    }
    state.rpm = 0;
    determineLedColors(state, 0, colors);
    assertAllOff(colors);
}

// check optimal shift rpms at each gear, also check that at top gear no upshift
static void test_optimal_shift() {
    const uint16_t expected[] = {3834, 3450, 3220, 2875, 2831, 0};
    for (uint8_t gear = 1; gear <= NUM_GEARS; ++gear) {
        assert(optimalShiftRpm(gear) == expected[gear - 1]);
        if (gear == NUM_GEARS) {
            assert(!shouldUpshift(REDLINE_RPM, gear));
        } else {
            const uint16_t threshold = expected[gear - 1];
            assert(!shouldUpshift(threshold - 1, gear));
            assert(shouldUpshift(threshold, gear));
            assert(shouldUpshift(threshold + 1, gear));
            full_state state = activeState(NORMAL);
            LedColor colors[LED_COUNT];
            for (uint32_t rpm : {uint32_t(threshold), uint32_t(threshold + 1)}) {
                state.gear = gear;
                state.rpm = rpm;
                determineLedColors(state, 0, colors);
                assertAllRed(colors);
                determineLedColors(state, FLASH_HALF_PERIOD_MS, colors);
                assertAllOff(colors);
            }
        }
    }
    assert(optimalShiftRpm(0) == 0 && optimalShiftRpm(NUM_GEARS + 1) == 0);
    assert(!shouldUpshift(3000, 0) && !shouldUpshift(3000, NUM_GEARS + 1));
}

// check green shift indicator led appears during normal but not race and show up 
// in right spots
static void test_mode_button_and_marker() {
    const int markers[] = {13, 12, 11, 10, 10, -1};
    for (uint8_t gear = 1; gear <= NUM_GEARS; ++gear) {
        full_state state;
        state = updateSM(state, true, 280, gear, false, 0);
        LedColor colors[LED_COUNT];
        determineLedColors(state, 0, colors);
        assertStrip(colors, 1, markers[gear - 1]);
        state = updateSM(state, false, 0, 1, true, 1);
        assert(state.mode == RACE);
        determineLedColors(state, 1, colors);
        assertStrip(colors, 1);
        state = updateSM(state, false, 0, 1, true, 2);
        assert(state.mode == RACE);
        state = updateSM(state, false, 0, 1, false, 3);
        state = updateSM(state, false, 0, 1, true, 4);
        assert(state.mode == NORMAL);
        determineLedColors(state, 4, colors);
        assertStrip(colors, 1, markers[gear - 1]);

        //  check also marker appears even when overriding already lit 
        // led when switching to normal
        state = updateSM(state, true, 6720, gear, false, 5);
        determineLedColors(state, 5, colors);
        if (gear < NUM_GEARS) assertAllRed(colors);
        else assertStrip(colors, 24);
    }
}

// check state machine kinda just works and like leds will light up 
// arccording to new can frames
static void test_sm_func() {
    for (int mode = NORMAL; mode <= RACE; ++mode) {
        full_state state = activeState(static_cast<indicator_mode>(mode));
        LedColor colors[LED_COUNT];
        state = updateSM(state, true, 5600, 1, false, 10);
        assert(state.rpm == 5600 && state.gear == 1 && state.mode == mode);
        assert(state.savedClock == 10 && state.activated && !state.ended);
        determineLedColors(state, 10, colors);
        if (mode == NORMAL) assertAllRed(colors);
        else assertStrip(colors, 20);
        state = updateSM(state, true, 840, 4, false, 20);
        assert(state.rpm == 840 && state.gear == 4 && state.mode == mode);
        determineLedColors(state, 20, colors);
        assertStrip(colors, 3, mode == NORMAL ? 10 : -1);
        // A rejected packet must leave the previous LED output intact.
        state = updateSM(state, true, 5000, 0, false, 21);
        determineLedColors(state, 21, colors);
        assertStrip(colors, 3, mode == NORMAL ? 10 : -1);
        state = updateSM(state, true, 0, NUM_GEARS, false, 30);
        assert(state.activated && !state.ended);
        determineLedColors(state, 30, colors);
        assertAllOff(colors);
    }
}

// tests some transitions out of idle and out of end
static void test_transitions() {
    LedColor colors[LED_COUNT];
    full_state state;
    state = updateSM(state, false, 0, 1, true, 1);
    state = updateSM(state, false, 0, 1, false, 2);
    state = updateSM(state, false, 0, 1, true, 3);
    assert(state.mode == NORMAL && !state.activated);
    determineLedColors(state, 3, colors);
    assertAllOff(colors);

    state = updateSM(full_state{}, true, 280, 1, true, 10);
    assert(state.mode == RACE && state.activated);
    determineLedColors(state, 10, colors);
    assertStrip(colors, 1);
    state = updateSM(state, true, 560, 2, true, 11);
    assert(state.mode == RACE); 
    determineLedColors(state, 11, colors);
    assertStrip(colors, 2);

    for (int mode = NORMAL; mode <= RACE; ++mode) {
        state = activeState(static_cast<indicator_mode>(mode));
        state = updateSM(state, false, 0, 1, false, DATA_TIMEOUT_MS);
        state = updateSM(state, false, 0, 1, false, DATA_TIMEOUT_MS + 1);
        assert(state.ended && state.mode == mode);
        determineLedColors(state, DATA_TIMEOUT_MS + 1, colors);
        assertAllOff(colors);
        state = updateSM(state, true, 1000, 0, true, DATA_TIMEOUT_MS + 2);
        assert(state.ended && state.mode != mode); // button still works in END.
        determineLedColors(state, DATA_TIMEOUT_MS + 2, colors);
        assertAllOff(colors);
        state = updateSM(state, false, 0, 1, false, DATA_TIMEOUT_MS + 3);
        state = updateSM(state, true, 560, 2, true, DATA_TIMEOUT_MS + 4);
        assert(!state.ended && state.activated && state.mode == mode);
        assert(state.rpm == 560 && state.gear == 2);
        determineLedColors(state, DATA_TIMEOUT_MS + 4, colors);
        assertStrip(colors, 2, mode == NORMAL ? 12 : -1);
    }
}

// check redline flashing stops when going to lower RPMs 
static void test_redline() {
    for (int mode = NORMAL; mode <= RACE; ++mode) {
        full_state state = activeState(static_cast<indicator_mode>(mode));
        LedColor colors[LED_COUNT];
        state = updateSM(state, true, REDLINE_RPM, 1, false, 100);
        assert(state.rpm == REDLINE_RPM && !state.ended && state.mode == mode);
        determineLedColors(state, 0, colors);
        assertAllRed(colors);
        determineLedColors(state, 250, colors);
        assertAllOff(colors);
        state = updateSM(state, true, 280, 1, false, 251);
        determineLedColors(state, 251, colors);
        assertStrip(colors, 1, mode == NORMAL ? 13 : -1);
    }
}

int main() {
    test_idle();
    test_activation();
    test_mode_button();
    test_can_timeout();
    test_timeout_CAN_refresh();
    test_end_recovery();
    test_startup_timeout();
    test_led_scale();
    test_led_thresholds();
    test_optimal_shift();
    test_mode_button_and_marker();
    test_sm_func();
    test_transitions();
    test_redline();
    std::puts("all indicator tests passed");
}
