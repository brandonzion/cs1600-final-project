# Integration and system tests

Run all existing unit tests and the integration/system tests from the repo root:

```sh
sh tests/run_tests.sh
```

Choose individual suites:

```sh
sh tests/run_tests.sh indicator
sh tests/run_tests.sh engine
sh tests/run_tests.sh system
sh tests/run_tests.sh engine indicator
```

`--indicator`, `--engine`, and `--system` flags also work. No arguments (or `all`) runs
every suite.


## Tests

`test_system.cpp` has both engine and simulator `.ino` files, renaming their instances so both sketches run together. It connects the indicator, engine, serial communication, and physical inputs and outputs.
The mock Stream moves serialized bytes between the sketches. Fake pin/analog inputs enter through the sketches' readers.
FastLED records the output pixel buffer. WDT records the number of refreshes.


| Group | Testing document coverage |
| --- | --- |
| Startup | Initial simulator values, delivered initial frame, normal/idle indicator, all-off output, baud, watchdog initialization/feed call |
| Acceleration/deceleration | Potentiometer -> RPM -> comm frame -> state machine -> LED strip; throttle release lowers RPM and reduces the strip |
| Potentiometer integration | Minimum/midpoint/maximum analog readings with expected RPM |
| Shifts/boundaries | Active-low inputs, gear shifts, transmitted gear, gear ratio affects rpms, bottom/top gear limits |
| Mode/marker | Received gears sets optimal shift marker, button changes mode, button debouncing, marker disappears/restores depending on mode |
| Redline/timeout/recovery | Engine reaches redline and leds flash, 30 second no communication enters END and blanks LEDs, can recover out of end state |
| Transport integration | Independent expected bytes, partial packets, back-to-back frames, DLC 0/8, invalid send IDs/DLC, corrupt checksum rejection/recovery, decoder ID/length rejection, rejected packet does not refresh timer, 20-ms send boundary |

## VS Code IntelliSense

test runner calls `configure_intellisense.py` because vs code gets confused on which files to include on the tests in this folder since we have the mocked objects. 
```sh
python3 tests/configure_intellisense.py
```
