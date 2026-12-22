#!/bin/bash
set -e
W="$1"
mkdir -p "$W/tools"
docker run --rm -v gbar3-wasm-work:/b:ro -v "$W/tools":/o gbar3-wasm-build bash -c '
c(){ cp "$1" "/o/$2.cjs"; cp "$1.wasm" "/o/$2.wasm" 2>/dev/null || cp "${1%.js}.wasm" "/o/$2.wasm"; }
c /b/gcc/gcc/cc1 cc1; c /b/gcc/gcc/cc1plus cc1plus
c /b/binutils/gas/as-new as; c /b/binutils/ld/ld-new ld; c /b/binutils/binutils/objcopy objcopy; c /b/binutils/binutils/ar ar
for t in bin2s grit ndstool; do c /b/small/$t.js $t; done'
ls -l "$W/tools"
