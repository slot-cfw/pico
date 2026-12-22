#!/bin/bash
set -e
T="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$1/work" "$1/out"
W="$(cd "$1" && pwd)"
bash "$T/fetch.sh" "$W/work"
TAG=4.0.10
[ "$(docker info --format '{{.Architecture}}')" = aarch64 ] && TAG=4.0.10-arm64
docker build -q --build-arg TAG=${EMSDK:-$TAG} -t gba-builder-tools "$T"
run() { docker run --rm --cpus 4 -v "$T":/s:ro -v "${VOLUME:-gba-builder-tools}":/b -v "$W/work":/d:ro "$@"; }
run gba-builder-tools bash /s/build_unxz.sh
run gba-builder-tools bash /s/build_small.sh
run gba-builder-tools bash /s/build_binutils.sh
run gba-builder-tools bash /s/build_gcc.sh
run -v "$W/out":/o gba-builder-tools bash /s/collect.sh
