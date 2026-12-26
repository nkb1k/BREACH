#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
temp=$(mktemp -d)
trap 'rm -f "$temp/check" && rmdir "$temp"' EXIT
clang++ -std=c++17 -fobjc-arc -framework CoreLocation -framework AppKit -Wall -Wextra -Werror -O1 -I../firmware/main weather_test.mm ../firmware/main/{breach,life,crossing}.cpp -o "$temp/check"
"$temp/check"
"$temp/check" show | ffmpeg -v error -y -f rawvideo -pix_fmt rgb565le -s 160x120 -i - -vf 'scale=320:240:flags=neighbor,tile=4x2' -frames:v 1 weather.png
