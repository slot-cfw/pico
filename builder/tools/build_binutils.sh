#!/bin/bash
set -e
export PATH=/d/devkit/devkitARM/bin:$PATH
mkdir -p /b/src
cd /b/src
[ -d binutils ] || cp -a /d/dl/binutils/x/binutils-2.43.1 binutils
mkdir -p /b/binutils
cd /b/binutils
F="-O2 -DNDEBUG -Wno-error -DHAVE_PSIGNAL=1"
L="-O2 -sALLOW_MEMORY_GROWTH -sSTACK_SIZE=8MB -sMODULARIZE -sEXPORT_NAME=createTool -sINVOKE_RUN=0 -sFORCE_FILESYSTEM -sEXIT_RUNTIME=1 -sEXPORTED_RUNTIME_METHODS=FS,callMain -sENVIRONMENT=web,worker,node -sMAXIMUM_MEMORY=4GB"
[ -f Makefile ] || CFLAGS="$F" CXXFLAGS="$F" emconfigure ../src/binutils/configure --host=wasm32-unknown-emscripten --build=aarch64-unknown-linux-gnu --target=arm-none-eabi --prefix=/tc --disable-nls --disable-werror --enable-plugins --disable-gdb --disable-gprof --disable-gprofng --disable-sim --disable-shared --enable-poison-system-directories --without-zstd
emcc -O2 -DHAVE_STDINT_H -DHAVE_INTTYPES_H -I/b/src/binutils/include -c /d/scripts/stubplugin.c -o /b/stubplugin.o
time emmake make -j4 MAKEINFO=true LDFLAGS="$L" all-gas all-ld all-binutils
rm -f ld/ld-new*
emmake make -C ld MAKEINFO=true LDFLAGS="$L /b/stubplugin.o" ld-new
ls -l gas/as-new* ld/ld-new* binutils/objcopy*
