#!/bin/sh
# Зібрати перевірку й зробити знімки: tools/dyvytys.sh [тека збірки] [тека знімків]
B=${1:-build-test}; O=${2:-znimky}; mkdir -p "$O"
cmake -S "$(dirname "$0")/.." -B "$B" >/dev/null && cmake --build "$B" >/dev/null && "$B/gametest" 2556 1179 3 59 59 21 0 "$O/"
