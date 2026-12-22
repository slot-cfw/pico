#!/bin/bash
set -e
mkdir -p /o/tools /o/licenses /tmp/wasm
c() { cp "$1" "/o/tools/$2.js"; cp "$3" "/tmp/wasm/$2.wasm"; }
for t in cc1 cc1plus; do c /b/gcc/gcc/$t $t /b/gcc/gcc/$t.wasm; done
c /b/binutils/gas/as-new as /b/binutils/gas/as-new.wasm
c /b/binutils/ld/ld-new ld /b/binutils/ld/ld-new.wasm
for t in objcopy ar; do c /b/binutils/binutils/$t $t /b/binutils/binutils/$t.wasm; done
for t in bin2s grit ndstool; do c /b/small/$t.js $t /b/small/$t.wasm; done
cp /b/unxz/unxz.wasm /o/
node /s/pack.mjs /tmp/pack /tmp/wasm /d/sysroot
stat -c %s /tmp/pack > /o/pack.size
xz -T1 --check=crc32 --lzma2=preset=9e,dict=128MiB -c /tmp/pack > /o/pack.xz
L=/o/licenses
cp /d/dl/gcc/x/gcc-14.2.0/COPYING3 $L/gpl-3.txt
cp /d/dl/gcc/x/gcc-14.2.0/COPYING.RUNTIME $L/gcc-runtime-exception.txt
cp /d/dl/gmp/x/gmp-6.3.0/COPYING.LESSERv3 $L/lgpl-3.txt
cp /d/dl/grit/x/grit-0.9.2/license-gpl.txt $L/grit-gpl-2.txt
cp /d/dl/grit/x/grit-0.9.2/licence-mit.txt $L/grit-mit.txt
cp /d/devkit/libnds/libnds_license.txt $L/libnds.txt
cp /d/dl/xz-embedded/x/*/COPYING $L/xz-embedded.txt
