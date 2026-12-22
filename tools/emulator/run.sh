#!/bin/sh
set -eu
if [ $# -lt 1 ] || [ -z "${EMU_CARD:-}" ]; then
    echo "usage: EMU_CARD=FOLDER run.sh NAME [KEY | KEY+KEY | tap | wait:SECONDS | down:KEY | up:KEY | burst:SHOTS]..."
    exit 2
fi
here=$(cd "$(dirname "$0")" && pwd)
card=$(cd "$EMU_CARD" && pwd)
out="$here/../../build/emulator/$1"
rm -rf "$out"
mkdir -p "$out"
out=$(cd "$out" && pwd)
shift
docker run --rm --cpus 2 -e EMU_FULL="${EMU_FULL:-}" -v "$here/inside.sh:/inside.sh:ro" -v "$card:/card:ro" -v "$out:/out" \
    slot-spike-melon timeout 75 bash /inside.sh "$@"
