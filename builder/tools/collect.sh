#!/bin/bash
set -e
mkdir -p /o/tools /o/licenses
c() { cp "$1" "/o/tools/$2.cjs"; cp "$3" "/o/tools/$2.wasm"; }
for t in cc1 cc1plus; do c /b/gcc/gcc/$t $t /b/gcc/gcc/$t.wasm; done
c /b/binutils/gas/as-new as /b/binutils/gas/as-new.wasm
c /b/binutils/ld/ld-new ld /b/binutils/ld/ld-new.wasm
for t in objcopy ar; do c /b/binutils/binutils/$t $t /b/binutils/binutils/$t.wasm; done
for t in bin2s grit ndstool; do c /b/small/$t.js $t /b/small/$t.wasm; done
L=/o/licenses
cp /d/dl/gcc/x/gcc-14.2.0/COPYING3 $L/gpl-3.txt
cp /d/dl/gcc/x/gcc-14.2.0/COPYING.RUNTIME $L/gcc-runtime-exception.txt
cp /d/dl/gmp/x/gmp-6.3.0/COPYING.LESSERv3 $L/lgpl-3.txt
cp /d/dl/grit/x/grit-0.9.2/license-gpl.txt $L/grit-gpl-2.txt
cp /d/dl/grit/x/grit-0.9.2/licence-mit.txt $L/grit-mit.txt
cp /d/devkit/libnds/libnds_license.txt $L/libnds.txt
cp -r /d/sysroot /o/
