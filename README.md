# RPM Shift Light Indicator & Engine Simulator

![Project overview slide showing the simulator hardware, RPM shift lights, and normal/race modes](docs/milestone-overview.png)

[View the original milestone overview PDF](docs/milestone-overview.pdf).

Two Arduino boards simulate a vehicle engine and display its RPM on an LED strip.
A potentiometer controls throttle, two buttons control gear shifts, and the
simulator sends RPM and gear to the indicator using CAN-style frames over UART.
Serial Monitor and Serial Plotter output help visualize and debug operation.

- **Normal mode:** a green marker shows the current gear's recommended upshift
  point. The strip flashes red at that threshold.
- **Race mode:** the strip shows RPM progression and flashes red at redline.
- **Mode button:** switches between normal and race; startup defaults to normal.
- **Communication timeout:** 30 seconds without a valid engine frame turns the
  LEDs off. A valid frame restores the display while preserving the mode.

## Code

| Folder | Contents |
| --- | --- |
| [indicator/](indicator/) | Mode-button interrupt, state machine, LED calculations, and indicator sketch |
| [simulator/](simulator/) | Throttle and shift inputs, engine model, and simulator sketch |
| [shared/](shared/) | Vehicle parameters, engine-state encoding, and UART transport |
| [tests/](tests/) | Mock hardware and integration/system tests |

## Run tests

From the repository root, with Python 3 and a C++17 compiler installed:

```sh
sh tests/run_tests.sh
```

Run a specific suite:

```sh
sh tests/run_tests.sh --indicator
sh tests/run_tests.sh --engine
sh tests/run_tests.sh --system
```

These tests run without physical hardware. See [the testing documentation](tests/README.md)
for the mock interfaces and test coverage.

On macOS with Command Line Tools installed, generate a coverage report with:

```sh
sh tests/run_coverage.sh
open .cache/coverage/html/index.html
```
