#!/bin/bash
# Compile the actual capture worker against the fault-injection doubles in the test.
set -euo pipefail
cd "$(dirname "$0")"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir "$work/driver"
for name in driver/{i2s_std,i2s_tdm,i2c_master} nvs nvs_flash esp_{partition,log,codec_dev_defaults,heap_caps,timer,mn_models,mn_speech_commands} model_path; do
    touch "$work/$name.h"
done
c++ -std=c++17 -Wall -Wextra -Werror -O1 -fsanitize=address,undefined -I"$work" -I../firmware/main capture_fault_test.cpp ../firmware/main/life.cpp -o "$work/check"
"$work/check"
