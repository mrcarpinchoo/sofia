#!/usr/bin/env bash
# Host-stub build of the unmodified firmware sketch and execution of the test harness.
# Writes results/firmware_host_test.json and results/fw_pwm_series.csv
set -e
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$(cd "$HERE/../.." && pwd)"
SKETCH="$ROOT/source/SOFIA_Camara_Tracking/SOFIA_Tracking/SOFIA_Tracking.ino"
g++ -std=c++17 -O0 -Wall -Wno-unused-variable -Wno-unused-function -I"$HERE" -DSKETCH_PATH="\"$SKETCH\"" "$HERE/harness.cpp" -o "$HERE/fw_host_test"
"$HERE/fw_host_test" "$ROOT/results" > "$ROOT/results/firmware_host_test.json"
rm -f "$HERE/fw_host_test"
echo "wrote results/firmware_host_test.json"
