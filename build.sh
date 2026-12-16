#!/usr/bin/env bash
# Native Windows x64, no distributed non-system DLLs. Run from the project root.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build dist
CXX="${CXX:-x86_64-w64-mingw32-g++}"
WINDRES="${WINDRES:-x86_64-w64-mingw32-windres}"
PP="${PP:-x86_64-w64-mingw32-gcc}"
(
 cd src
 "$WINDRES" --preprocessor="$PP" --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED -c 65001 Floevale.rc -O coff -o ../build/res.o
)
"$CXX" -std=c++17 -O3 -mtune=generic -ffunction-sections -fdata-sections -finput-charset=UTF-8 -fexec-charset=UTF-8 \
  -Wall -Wextra -Wpedantic -Wl,--gc-sections,--no-insert-timestamp,--nxcompat,--dynamicbase,--high-entropy-va \
  -static -static-libgcc -static-libstdc++ -s -municode -mwindows src/main.cpp build/res.o \
  -lgdi32 -luser32 -lshell32 -ldwmapi -lwtsapi32 -lole32 -lwindowscodecs -luuid -o dist/Floevale.exe



