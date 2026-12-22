#!/bin/sh
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
launcher=${LAUNCHER:-$here/launcher/launcher.nds}
programs=${PROGRAMS:-$here/spike/launch-test/sdcard/_slot}
marker=ds-carousel-launcher

stop() { echo "install: $1" >&2; exit 1; }
is_ours() { LC_ALL=C grep -aq "$marker" "$1"; }
put() {
    if cmp -s "$1" "$2"; then return; fi
    cp "$1" "$2.new"
    if ! cmp -s "$1" "$2.new"; then
        rm -f "$2.new"
        stop "$2 did not copy correctly"
    fi
    mv -f "$2.new" "$2"
}

[ $# -ge 1 ] || stop "usage: install.sh CARD [--undo]"
card=$1
boot="$card/_picoboot.nds"
original="$card/pico-launcher.nds"

if [ "${2:-}" = --undo ]; then
    [ -f "$original" ] || stop "there is no pico-launcher.nds to put back"
    if [ -f "$boot" ] && ! is_ours "$boot"; then
        stop "_picoboot.nds is not ours, so it was left alone"
    fi
    mv -f "$original" "$boot"
    echo "Pico Launcher opens at startup again"
    exit 0
fi

[ -f "$boot" ] || stop "$card has no _picoboot.nds, so it does not look like a DS Pico card"
[ -f "$launcher" ] || stop "build the launcher first"
is_ours "$launcher" || stop "$launcher is not the launcher"
if ! is_ours "$boot" && [ -e "$original" ] && ! cmp -s "$boot" "$original"; then
    stop "_picoboot.nds is not ours and pico-launcher.nds already exists"
fi
for file in GBARunner3.nds gameyob.nds menu/picoLoader9.bin menu/picoLoader7.bin; do
    [ -f "$programs/$file" ] || stop "$programs/$file is missing"
done

mkdir -p "$card/_slot/menu"
for file in GBARunner3.nds gameyob.nds menu/picoLoader9.bin menu/picoLoader7.bin; do
    put "$programs/$file" "$card/_slot/$file"
done
is_ours "$boot" || put "$boot" "$original"
put "$launcher" "$boot"
echo "Launcher installed"
