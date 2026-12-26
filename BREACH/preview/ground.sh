#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/check" && rmdir "$tmp"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -O2 -I../firmware/main ground_test.cpp ../firmware/main/{breach,life}.cpp -o "$tmp/check"
"$tmp/check"
raw=(-v error -y -f rawvideo -pix_fmt rgb565le -s 160x120 -r 25 -i -)
"$tmp/check" stills | ffmpeg "${raw[@]}" -vf 'scale=320:240:flags=neighbor,tile=5x2' -frames:v 1 ground.png
"$tmp/check" walk | ffmpeg "${raw[@]}" -filter_complex 'scale=480:360:flags=neighbor,split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=none' -loop 0 ground.gif
"$tmp/check" actions | ffmpeg "${raw[@]}" -vf 'scale=320:240:flags=neighbor,tile=4x4' -frames:v 1 tilted.png
