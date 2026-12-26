#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/scene" && rmdir "$tmp"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -O2 -I../firmware/main depth.cpp ../firmware/main/{breach,life}.cpp -o "$tmp/scene"
input=(-v error -y -f rawvideo -pix_fmt rgb565le -s 160x120 -r 25 -i -)
"$tmp/scene" | ffmpeg "${input[@]}" -vf 'scale=320:240:flags=neighbor,tile=3x1' -frames:v 1 depth.png
"$tmp/scene" move | ffmpeg "${input[@]}" -filter_complex "scale=640:480:flags=neighbor,split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=none" -loop 0 depth.gif
