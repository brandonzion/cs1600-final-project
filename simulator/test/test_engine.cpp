// Unit testing for simulator functions
// From the repo root:
//   g++ -std=c++11 -Wall simulator/engine.cpp simulator/test/test_engine.cpp
//       -o test_engine && ./test_engine
#include <cstdio>
#include "../engine.h"
#include "../config.h"
#include "../src/shared/vehicle.h"
#include "../src/shared/link.h"

static int failures = 0;
#define CHECK(cond)                                                          \
  do {                                                                       \
    if (!(cond)) { std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); failures++; } \
  } while (0)

// potentiometer to RPM/throttle calculator
static void test_pot_to_throttle() {
  CHECK(potToThrottle(0, ADC_MAX) == 0.0f);
  CHECK(potToThrottle(ADC_MAX, ADC_MAX) == 1.0f);
  CHECK(potToThrottle(10, ADC_MAX) == 0.0f);             
  CHECK(potToThrottle(-5, ADC_MAX) == 0.0f);             
  CHECK(potToThrottle(ADC_MAX + 50, ADC_MAX) == 1.0f);   
}

// runs the model for some milliseconds at fixed throttle.
static float run(float rpm, float throttle, uint8_t gear, unsigned long ms) {
  for (unsigned long t = 0; t < ms; t += CAN_TX_INTERVAL)
    rpm = updateRpm(rpm, throttle, gear, CAN_TX_INTERVAL / 1000.0f);
  return rpm;
}

// RPM/throttle calculator
static void test_engine_model() {
  CHECK(run(0, 1.0f, 1, 1000) > 0);                         
  CHECK(run(4000, 0.0f, 1, 1000) < 4000);                   
  CHECK(run(0, 1.0f, 1, 10000) == (float)REDLINE_RPM);      
  CHECK(run(3000, 0.0f, 1, 10000) == 0.0f);                 
  CHECK(run(2000, 1.0f, 1, 500) > run(2000, 1.0f, NUM_GEARS, 500));  
}

// gears affecting rpms
static void test_rpm_after_shift() {
  float up = rpmAfterShift(6000, 1, 2);
  CHECK(up < 6000);                                          
  CHECK(up > 6000 * GEAR_RATIOS[1] / GEAR_RATIOS[0] - 1 &&
        up < 6000 * GEAR_RATIOS[1] / GEAR_RATIOS[0] + 1);
  CHECK(rpmAfterShift(3000, 3, 2) > 3000);                   
  CHECK(rpmAfterShift(6500, 2, 1) == (float)REDLINE_RPM);    
}

// gear shifting
static void test_apply_shift() {
  CHECK(applyShift(1, GearShift::UPSHIFT) == 2);
  CHECK(applyShift(3, GearShift::DOWNSHIFT) == 2);
  CHECK(applyShift(3, GearShift::NONE) == 3);
  CHECK(applyShift(NUM_GEARS, GearShift::UPSHIFT) == NUM_GEARS);  
  CHECK(applyShift(1, GearShift::DOWNSHIFT) == 1);
}

// "pushes" the gear button for some time interval andcounts the number of shifts that occur in that interval
static int countShifts(ShiftInput& in, bool up, bool down,
                       unsigned long t0, unsigned long t1, GearShift want) {
  int n = 0;
  for (unsigned long t = t0; t < t1; t++)
    if (in.update(up, down, t) == want) n++;
  return n;
}

// tests holding buttons only changes gear by one
static void test_single_press_one_shift() {
  ShiftInput in;
  countShifts(in, false, false, 0, 100, GearShift::NONE);
  CHECK(countShifts(in, true, false, 100, 600, GearShift::UPSHIFT) == 1);  
  CHECK(countShifts(in, false, false, 600, 700, GearShift::UPSHIFT) == 0); 
}

// repeatedly pressing gears
static void test_two_presses_two_shifts() {
  ShiftInput in;
  int n = 0;
  n += countShifts(in, false, true, 0, 200, GearShift::DOWNSHIFT);
  n += countShifts(in, false, false, 200, 400, GearShift::DOWNSHIFT);
  n += countShifts(in, false, true, 400, 600, GearShift::DOWNSHIFT);
  CHECK(n == 2);
}

// simultaneous gear change push r ignored
static void test_simultaneous_is_none() {
  ShiftInput in;
  CHECK(countShifts(in, true, true, 0, 300, GearShift::UPSHIFT) == 0);
  ShiftInput in2;
  CHECK(countShifts(in2, true, true, 0, 300, GearShift::DOWNSHIFT) == 0);
}

int main() {
  test_pot_to_throttle();
  test_engine_model();
  test_rpm_after_shift();
  test_apply_shift();
  test_single_press_one_shift();
  test_two_presses_two_shifts();
  test_simultaneous_is_none();
  std::printf(failures ? "%d failure(s)\n" : "all engine tests passed\n", failures);
  return failures ? 1 : 0;
}
