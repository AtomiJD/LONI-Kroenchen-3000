#!/bin/sh
# Prüft die Firmware ohne Pico, unter WSL oder Linux. Aufruf: Tests/pruefen.sh VERGLEICHSORDNER [BILDORDNER]
# Vorher unter Windows:  node Tests/spur.mjs zufall > ORDNER/zufall.txt   und   node Tests/spur.mjs bilder > ORDNER/bilder.txt
set -e
cd "$(dirname "$0")/.."
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
F="-DLFS_NO_DEBUG -DLFS_NO_ERROR -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined"
g++ -std=c++17 -Wall -Wextra $F Tests/kern.cpp -o "$T/kern" & A=$!
gcc $F -c pico/littlefs/lfs.c -o "$T/lfs.o" & B=$!
gcc $F -c pico/littlefs/lfs_util.c -o "$T/util.o" & C=$!
g++ -std=c++17 -Wall -Wextra -Wno-misleading-indentation $F -c Tests/geraet.cpp -o "$T/geraet.o" & D=$!
wait $A; wait $B; wait $C; wait $D
g++ $F "$T/geraet.o" "$T/lfs.o" "$T/util.o" -o "$T/geraet"
"$T/kern" Tests/sprache.txt "$1/zufall.txt" "$1/bilder.txt" & A=$!
ASAN_OPTIONS=detect_leaks=0 "$T/geraet" $2 & B=$!
R=0; wait $A || R=1; wait $B || R=1
exit $R
