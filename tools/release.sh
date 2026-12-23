#!/bin/sh
set -eu
[ $# -eq 1 ] || { echo "usage: release.sh VERSION"; exit 2; }
cd "$(dirname "$0")/.."
version=$1
programs=spike/launch-test/sdcard/_slot
loader=Pico_Loader_Enhanced_v1.1.0.zip
loader_sum=ab8ec5ab407bb8067c0cbd11687f99c5e3662e9d7d3c2ed31a07ce5f9227b555
work=build/release
card=$work/card
out=$work/slot-pico-$version.zip

stop() { echo "release: $1" >&2; exit 1; }

mkdir -p "$work"
[ -f "$work/$loader" ] || curl -fsSL -o "$work/$loader" \
    "https://github.com/rasalopa/pico-loader/releases/download/enhanced-v1.1.0/$loader"
[ "$(shasum -a 256 "$work/$loader" | cut -d' ' -f1)" = "$loader_sum" ] || stop "$loader is not the one we expect"

rm -rf "$card" "$out"
mkdir -p "$card/_slot/menu/screens" "$card/_slot/licenses"
for system in NDS GBA GBC GB; do mkdir -p "$card/Games/$system"; done
unzip -q "$work/$loader" -d "$card"
cp launcher/launcher.nds "$card/_picoboot.nds"
for file in gameyob.nds menu/picoLoader7.bin menu/picoLoader9.bin menu/screens/screens.bin; do
    cp "$programs/$file" "$card/_slot/$file"
done
cp LICENSE "$card/_slot/licenses/slot-pico.txt"
cp licenses/*.txt "$card/_slot/licenses/"

LC_ALL=C grep -aq ds-carousel-launcher "$card/_picoboot.nds" || stop "launcher.nds is not the launcher"
[ -z "$(find "$card" -iname '*gbarunner*')" ] || stop "GBARunner3 cannot be shared"
[ -z "$(find "$card" -type f ! -name '*.nds' ! -name '*.bin' ! -name '*.txt')" ] || stop "unexpected files"
(cd "$card" && COPYFILE_DISABLE=1 zip -qrX "../$(basename "$out")" . -x '*.DS_Store' '._*')
unzip -l "$out"
shasum -a 256 "$out"
