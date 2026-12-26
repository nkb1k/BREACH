#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
temp=$(mktemp -d)
trap 'rm -f "$temp/voice" && rmdir "$temp"' EXIT
c++ -std=c++17 -O2 -Wall -Wextra -Werror -I../firmware/main voice_test.cpp ../firmware/main/life.cpp -o "$temp/voice"
"$temp/voice" demo | ffmpeg -loglevel error -y -f s16le -ar 16000 -ac 1 -i - -c:a pcm_s16le voices.wav
