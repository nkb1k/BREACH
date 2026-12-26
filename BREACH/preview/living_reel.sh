#!/bin/bash
set -eo pipefail
cd "$(dirname "$0")/.."
d=releases/preview
mkdir -p "$d"
clang++ -O2 -std=c++17 -Ifirmware/main preview/living_reel.cpp firmware/main/{life,breach}.cpp -o "$d/reel"
"$d/reel" | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb565le -s 480x240 -r 20 -i - -filter_complex 'scale=960:480:flags=neighbor,split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=none' "$d/小屋生活.gif"
