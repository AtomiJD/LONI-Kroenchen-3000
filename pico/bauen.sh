#!/bin/sh
# Baut die Firmware für Pico 2 und Pico 2 W, unter WSL oder Linux. Ergebnis: firmware/Loni2-Pico2.uf2 und Loni2-Pico2W.uf2
# Braucht pico-sdk 2.x und Arm GNU. Andere Orte über PICO_SDK_PATH, PICO_TOOLCHAIN_PATH und BAU angeben.
set -e
cd "$(dirname "$0")"
: "${PICO_SDK_PATH:=$HOME/pico2350/pico-sdk}" "${PICO_TOOLCHAIN_PATH:=$HOME/pico2350/toolchain}" "${BAU:=$HOME/loni2-bau}"
export PICO_SDK_PATH PICO_TOOLCHAIN_PATH
build() {
    mkdir -p "$BAU/$1"
    { cmake -G Ninja -B "$BAU/$1" -S . -DPICO_BOARD="$1" -DCMAKE_BUILD_TYPE=Release ${PICOTOOL:+-Dpicotool_DIR="$PICOTOOL"} &&
      ninja -C "$BAU/$1"; } > "$BAU/$1.log" 2>&1 || { grep -E "error|Error|overflow" "$BAU/$1.log" | grep -v "^/.*-DLFS" | cut -c1-300 | head -30; echo "$1: Bau fehlgeschlagen, siehe $BAU/$1.log"; return 1; }
    cp "$BAU/$1/loni2.uf2" "../firmware/$2"
    echo "firmware/$2 fertig"
}
build pico2 Loni2-Pico2.uf2 & A=$!
build pico2_w Loni2-Pico2W.uf2 & B=$!
R=0; wait $A || R=1; wait $B || R=1
exit $R
