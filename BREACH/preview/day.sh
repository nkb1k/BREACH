#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
temp=$(mktemp -d)
trap 'rm -f "$temp/day" && rmdir "$temp"' EXIT
main=${BREACH_MAIN:-../firmware/main}
c++ -std=c++17 -Wall -Wextra -Werror -O2 -I"$main" day.cpp "$main"/{life,crossing,breach}.cpp -o "$temp/day"
"$temp/day" "$@"
