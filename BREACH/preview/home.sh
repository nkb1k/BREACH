#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/check" && rmdir "$tmp"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -O2 -I../firmware/main home_test.cpp ../firmware/main/{breach,life,crossing}.cpp -o "$tmp/check"
raw=(-v error -y -f rawvideo -pix_fmt rgb565le -s 160x120 -r 25 -i -)
"$tmp/check" stills | ffmpeg "${raw[@]}" -vf 'scale=320:240:flags=neighbor,tile=4x4' -frames:v 1 home.png
"$tmp/check"
"$tmp/check" play | ffmpeg "${raw[@]}" -filter_complex 'scale=480:360:flags=neighbor,split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=none' -loop 0 home.gif
"$tmp/check" visit | ffmpeg "${raw[@]}" -filter_complex 'scale=480:360:flags=neighbor,split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=none' -loop 0 visit.gif
