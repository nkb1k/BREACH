#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
temp=$(mktemp -d)
trap 'rm -f "$temp/sim" "$temp/frames.rgb" && rmdir "$temp"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -O2 -I../firmware/main desktop.cpp ../firmware/main/breach.cpp ../firmware/main/life.cpp -o "$temp/sim"
"$temp/sim" "$@" > "$temp/frames.rgb"
ffmpeg -v error -y -f rawvideo -pix_fmt rgb565le -s 160x120 -r 25 -i "$temp/frames.rgb" -filter_complex "scale=640:480:flags=neighbor,split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=none" -loop 0 breach.gif
