#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
out=../releases/preview
mkdir -p "$out"
work=$(mktemp -d)
trap 'rm -f "$work/frames.raw" "$work"/room-*.png && rmdir "$work"' EXIT
bash day.sh 20261222 "$work/frames.raw" > "$out/after.csv"
ffmpeg -v error -f rawvideo -pix_fmt rgb565le -s 160x120 -r 1 -i "$work/frames.raw" \
  -vf 'format=rgb24,tile=10x6' -start_number 0 "$work/room-%02d.png"
python3 agenda.py "$out" "$work"
