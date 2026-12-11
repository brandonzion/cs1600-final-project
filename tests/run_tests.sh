#!/bin/sh
set -eu

usage() {
    echo "Usage: sh tests/run_tests.sh [engine|indicator|system|capstone|all] ..."
    echo "Select one or more suites; no arguments runs all suites."
    echo "Options also accept -- prefixes (for example, --indicator)."
}

run_engine=false
run_indicator=false
run_system=false
run_capstone=false
if [ "$#" -eq 0 ]; then
    set -- all
fi
for suite in "$@"; do
    case "$suite" in
        engine|--engine) run_engine=true ;;
        indicator|--indicator) run_indicator=true ;;
        system|--system) run_system=true ;;
        capstone|--capstone) run_capstone=true ;;
        all|--all) run_engine=true; run_indicator=true; run_system=true; run_capstone=true ;;
        -h|--help) usage; exit 0 ;;
        *) echo "Unknown test suite: $suite" >&2; usage >&2; exit 2 ;;
    esac
done

cd "$(dirname "$0")/.."
build_dir=$(mktemp -d "${TMPDIR:-/tmp}/cs1600-tests.XXXXXX")
trap 'rm -rf "$build_dir"' EXIT HUP INT TERM
compiler=${CXX:-c++}
python3 tests/configure_intellisense.py

if "$run_engine"; then
    echo "running engine tests"
    "$compiler" -std=c++17 -Wall -Wextra simulator/engine.cpp simulator/test/test_engine.cpp -o "$build_dir/engine"
    "$build_dir/engine"
fi
if "$run_indicator"; then
    echo "running indicator tests"
    "$compiler" -std=c++17 -Wall -Wextra indicator/state_machine.cpp indicator/lighting.cpp indicator/test/test_indicator.cpp -o "$build_dir/indicator"
    "$build_dir/indicator"
fi
if "$run_system"; then
    echo "running system tests with mock hardware"
    "$compiler" -std=c++17 -Wall -Wextra -Ishared -Itests/fakes \
        simulator/engine.cpp \
        indicator/state_machine.cpp \
        indicator/lighting.cpp \
        shared/can_frame.cpp \
        shared/engine_can.cpp \
        shared/uart/uart_can.cpp \
        shared/can/encoder.cpp \
        shared/can/decoder.cpp \
        shared/can/crc.cpp \
        shared/can/stuffing.cpp \
        shared/capstone/bit_packing.cpp \
        shared/capstone/transport_frame.cpp \
        shared/capstone/uart_bitstream.cpp \
        tests/test_system.cpp \
        -o "$build_dir/system"
    "$build_dir/system"
fi
if "$run_capstone"; then
    echo "running capstone tests"

    echo "  bit packing"
    "$compiler" -std=c++17 -Wall -Wextra \
        shared/capstone/bit_packing.cpp \
        capstone_tests/test_bit_packing.cpp \
        -o "$build_dir/test_bit_packing"
    "$build_dir/test_bit_packing"

    echo "  CAN roundtrip"
    "$compiler" -std=c++17 -Wall -Ishared \
        shared/can_frame.cpp \
        shared/can/encoder.cpp \
        shared/can/decoder.cpp \
        shared/can/crc.cpp \
        shared/can/stuffing.cpp \
        capstone_tests/test_can_roundtrip.cpp \
        -o "$build_dir/test_can_roundtrip"
    "$build_dir/test_can_roundtrip"

    echo "  UART bitstream"
    "$compiler" -std=c++17 -Wall -Ishared -Itests/fakes \
        shared/can_frame.cpp \
        shared/can/encoder.cpp \
        shared/can/decoder.cpp \
        shared/can/crc.cpp \
        shared/can/stuffing.cpp \
        shared/capstone/bit_packing.cpp \
        shared/capstone/transport_frame.cpp \
        shared/capstone/uart_bitstream.cpp \
        capstone_tests/test_uart_bitstream.cpp \
        -o "$build_dir/test_uart_bitstream"
    "$build_dir/test_uart_bitstream"

    echo "  reliable UART"
    "$compiler" -std=c++17 -Wall -Ishared -Itests/fakes \
        shared/can_frame.cpp \
        shared/engine_can.cpp \
        shared/can/encoder.cpp \
        shared/can/decoder.cpp \
        shared/can/crc.cpp \
        shared/can/stuffing.cpp \
        shared/capstone/bit_packing.cpp \
        shared/capstone/transport_frame.cpp \
        shared/capstone/uart_bitstream.cpp \
        shared/capstone/reliable_uart.cpp \
        capstone_tests/test_reliable_uart.cpp \
        -o "$build_dir/test_reliable_uart"
    "$build_dir/test_reliable_uart"

    echo "  priority queue"
    "$compiler" -std=c++17 -Wall -Wextra -Ishared \
        shared/can_frame.cpp \
        shared/capstone/priority_queue.cpp \
        capstone_tests/test_priority_queue.cpp \
        -o "$build_dir/test_priority_queue"
    "$build_dir/test_priority_queue"

    # echo "  reliability metrics"
    # "$compiler" -std=c++17 -Wall -Wextra -Itests/fakes \
    #     shared/can_frame.cpp shared/engine_can.cpp \
    #     shared/capstone/uart_bitstream.cpp shared/capstone/reliable_uart.cpp \
    #     capstone_tests/test_reliability_metrics.cpp \
    #     -o "$build_dir/test_reliability_metrics"
    # "$build_dir/test_reliability_metrics"

    echo "  capstone system integration"
    "$compiler" -std=c++17 -Wall -Ishared -Itests/fakes \
        simulator/engine.cpp \
        indicator/state_machine.cpp \
        indicator/lighting.cpp \
        shared/can_frame.cpp \
        shared/can/encoder.cpp \
        shared/can/decoder.cpp \
        shared/can/crc.cpp \
        shared/can/stuffing.cpp \
        shared/capstone/bit_packing.cpp \
        shared/capstone/transport_frame.cpp \
        shared/capstone/uart_bitstream.cpp \
        shared/capstone/reliable_uart.cpp \
        shared/capstone/priority_queue.cpp \
        capstone_tests/test_system.cpp \
        shared/engine_can.cpp \
        shared/uart/uart_can.cpp \
        -o "$build_dir/test_capstone_system"
    "$build_dir/test_capstone_system"
fi