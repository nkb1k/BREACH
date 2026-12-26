#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
out="${1:-越界.app}/Contents"
serial=""
if [[ -f BoardSerial.local ]]; then
    serial=$(cat BoardSerial.local)
    if [[ ! "$serial" =~ ^([[:xdigit:]]{2}:){5}[[:xdigit:]]{2}$ ]]; then
        echo "BoardSerial.local 应仅含一行 USB 序列号，例如 AA:BB:CC:DD:EE:FF" >&2
        exit 1
    fi
fi
mkdir -p "$out/MacOS"
cp Info.plist "$out/"
if [[ -n "$serial" ]]; then
    plutil -insert BreachBoardSerial -string "$serial" "$out/Info.plist"
fi
if [[ -f WeatherFallback.local.plist ]]; then
    mkdir -p "$out/Resources"
    cp WeatherFallback.local.plist "$out/Resources/WeatherFallback.plist"
else
    rm -f "$out/Resources/WeatherFallback.plist"
fi
clang++ -std=c++17 -fobjc-arc -O2 -Wall -Wextra -I../firmware/main     -framework CoreLocation -framework ImageIO -framework AppKit -framework IOKit main.mm ../firmware/main/{breach,life}.cpp -o "$out/MacOS/Breach"
codesign --force --sign - "${1:-越界.app}"
codesign -v "${1:-越界.app}"
