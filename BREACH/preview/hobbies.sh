#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
temp=$(mktemp -d)
trap 'rm -f "$temp/hobbies" "$temp/frames.rgb" && rmdir "$temp"' EXIT
c++ -std=c++17 -Wall -Wextra -Werror -O2 -I../firmware/main hobby_test.cpp ../firmware/main/{breach,life,crossing}.cpp -o "$temp/hobbies"
"$temp/hobbies" preview > "$temp/frames.rgb"
ffmpeg -v error -y -f rawvideo -pix_fmt rgb565le -s 160x120 -r 20 -i "$temp/frames.rgb" -filter_complex "trim=end_frame=360,scale=480:360:flags=neighbor,split[a][b];[a]palettegen[p];[b][p]paletteuse=dither=none" -loop 0 hobbies.gif
ffmpeg -v error -y -f rawvideo -pix_fmt rgb565le -s 160x120 -r 20 -i "$temp/frames.rgb" -vf "select='eq(mod(n,120),58)',scale=320:240:flags=neighbor,tile=2x4" -frames:v 1 hobbies.png
