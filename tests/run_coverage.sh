#!/bin/sh
set -eu
cd "$(dirname "$0")/.."

compiler=/usr/bin/clang++
profdata=$(xcrun --find llvm-profdata)
cov=$(xcrun --find llvm-cov)
report_dir="$PWD/.cache/coverage"
mkdir -p "$report_dir"
build_dir=$(mktemp -d "${TMPDIR:-/tmp}/cs1600-coverage.XXXXXX")
trap 'rm -rf "$build_dir"' EXIT HUP INT TERM

"$compiler" -std=c++17 -Wall -Wextra -fprofile-instr-generate -fcoverage-mapping simulator/engine.cpp simulator/test/test_engine.cpp -o "$build_dir/engine"
"$compiler" -std=c++17 -Wall -Wextra -fprofile-instr-generate -fcoverage-mapping indicator/state_machine.cpp indicator/lighting.cpp indicator/test/test_indicator.cpp -o "$build_dir/indicator"
"$compiler" -std=c++17 -Wall -Wextra -fprofile-instr-generate -fcoverage-mapping -Itests/fakes simulator/engine.cpp indicator/state_machine.cpp indicator/lighting.cpp shared/engine_can.cpp shared/uart/uart_can.cpp tests/test_system.cpp -o "$build_dir/system"

LLVM_PROFILE_FILE="$build_dir/engine.profraw" "$build_dir/engine"
LLVM_PROFILE_FILE="$build_dir/indicator.profraw" "$build_dir/indicator"
LLVM_PROFILE_FILE="$build_dir/system.profraw" "$build_dir/system"
"$profdata" merge -sparse "$build_dir/engine.profraw" "$build_dir/indicator.profraw" "$build_dir/system.profraw" -o "$build_dir/combined.profdata"

exclude='(^|/)(tests|test)/|/Library/|/Applications/|/usr/'
"$cov" report "$build_dir/system" -object="$build_dir/engine" -object="$build_dir/indicator" -instr-profile="$build_dir/combined.profdata" -ignore-filename-regex="$exclude" > "$report_dir/summary.txt"
cat "$report_dir/summary.txt"
"$cov" show "$build_dir/system" -object="$build_dir/engine" -object="$build_dir/indicator" -instr-profile="$build_dir/combined.profdata" -ignore-filename-regex="$exclude" -show-branches=count -format=html -output-dir="$report_dir/html"
echo "HTML coverage report: $report_dir/html/index.html"
