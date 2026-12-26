#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p ../releases/preview
tmp=$(mktemp -d)
trap 'rm -f "$tmp/reel" && rmdir "$tmp"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -O2 -I../firmware/main desktop_reel.cpp ../firmware/main/{life,breach}.cpp -o "$tmp/reel"
"$tmp/reel" | ffmpeg -v error -y -f rawvideo -pix_fmt rgb565le -s 680x114 -r 30 -i - -filter_complex 'fps=15,scale=1360:228:flags=neighbor,split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=none' -loop 0 ../releases/preview/桌面生活.gif
