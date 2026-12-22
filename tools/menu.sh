#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/menu
cargo run -q --release --manifest-path tools/labels/Cargo.toml -- menu build/menu
cp launcher/arm9/data/font_small.bin build/menu/menu_body.bin
cc -std=c11 -D_DEFAULT_SOURCE -Wall -Wextra -Werror -O1 -Icore tools/menuscreens.c core/*.c -o build/menu/menuscreens
build/menu/menuscreens build/menu launcher/arm9/data build/menu/screens.bin
mkdir -p spike/launch-test/sdcard/_slot/menu/screens
cp build/menu/screens.bin spike/launch-test/sdcard/_slot/menu/screens/screens.bin
