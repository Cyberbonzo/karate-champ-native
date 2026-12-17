#!/usr/bin/env bash
set -euo pipefail
rom=$(realpath "${1:?usage: bash build.sh /path/to/kchamp.zip}")
cd "$(dirname "$0")"
python3 prepare.py "$rom" build
cc -O2 -c sound/emu2149.c -o build/emu2149.o
if [[ -n "${SDL3_HEADERS:-}" ]]; then
    sdl=(-I"$SDL3_HEADERS" -l:libSDL3.so.0)
else
    pkg-config --exists sdl3
    read -r -a sdl <<< "$(pkg-config --cflags --libs sdl3)"
fi
g++ -std=c++20 -O2 -I. board.cpp view.cpp client.cpp sound/z80.cpp build/translation.cpp build/emu2149.o "${sdl[@]}" -pthread -o build/KarateChamp
echo "Built build/KarateChamp"
