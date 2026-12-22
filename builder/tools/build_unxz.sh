#!/bin/bash
set -e
mkdir -p /b/unxz
X=$(echo /d/dl/xz-embedded/x/*)
/emsdk/upstream/bin/clang --target=wasm32 -O3 -fno-builtin -nostdlib --sysroot=/emsdk/upstream/emscripten/cache/sysroot -I"$X/linux/include/linux" -I"$X/userspace" -Wl,--no-entry -Wl,--export=__heap_base "$X"/linux/lib/xz/xz_{crc32,dec_stream,dec_lzma2}.c /s/unxz.c -o /b/unxz/unxz.wasm
ls -l /b/unxz
