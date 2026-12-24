#!/bin/bash
# Builds ScreenSwitcher.exe on Linux (needs g++-mingw-w64-x86-64-posix)
set -e; cd "$(dirname "$0")"; mkdir -p build
P=x86_64-w64-mingw32
$P-windres src/app.rc -I src -O coff -o build/res.o
for f in core display tv gfx panel bubble label settings main; do $P-g++-posix -std=c++17 -O2 -Wall -Wno-misleading-indentation -Wno-missing-field-initializers -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -DNTDDI_VERSION=0x0A000006 -DNOMINMAX -c src/$f.cpp -o build/$f.o & done; for j in $(jobs -p); do wait $j; done
$P-g++-posix -municode -mwindows -static -s build/*.o -o build/ScreenSwitcher.exe -ld2d1 -ldwrite -lwinhttp -liphlpapi -lws2_32 -lgdi32 -lshell32 -lole32 -luuid -ladvapi32
ls -la build/ScreenSwitcher.exe
