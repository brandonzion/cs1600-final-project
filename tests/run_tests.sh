#!/bin/sh
set -eu

usage() {
    echo "Usage: sh tests/run_tests.sh [engine|indicator|system|all] ..."
    echo "Select one or more suites; no arguments runs all suites."
    echo "Options also accept -- prefixes (for example, --indicator)."
}

run_engine=false
run_indicator=false
run_system=false
if [ "$#" -eq 0 ]; then
    set -- all
fi
for suite in "$@"; do
    case "$suite" in
        engine|--engine) run_engine=true ;;
        indicator|--indicator) run_indicator=true ;;
        system|--system) run_system=true ;;
        all|--all) run_engine=true; run_indicator=true; run_system=true ;;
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
    "$compiler" -std=c++17 -Wall -Wextra -Itests/fakes simulator/engine.cpp indicator/state_machine.cpp indicator/lighting.cpp shared/can_frame.cpp shared/engine_can.cpp shared/uart/uart_can.cpp tests/test_system.cpp -o "$build_dir/system"
    "$build_dir/system"
fi