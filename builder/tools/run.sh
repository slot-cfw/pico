#!/bin/bash
set -e
W="$(cd "$1" && pwd)"
T="$(cd "$(dirname "$0")" && pwd)"
docker build -q -t gbar3-wasm-build "$T"
for s in build_binutils.sh build_gcc.sh build_small.sh; do
docker run --rm --cpus 4 -v "$W":/d:ro -v "$T":/d/scripts:ro -v gbar3-wasm-work:/b gbar3-wasm-build bash "/d/scripts/$s"
done
bash "$T/collect.sh" "$W"
