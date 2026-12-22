#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
fail() { echo "install_test: $1"; exit 1; }
holds() { [ "$(cat "$1")" = "$2" ] || fail "$3"; }
snapshot() { (cd "$1" && find . -type f -exec cksum {} + | sort); }

LAUNCHER="$work/launcher.nds"
PROGRAMS="$work/programs"
export LAUNCHER PROGRAMS
printf 'ds-carousel-launcher one' > "$LAUNCHER"
mkdir -p "$PROGRAMS/menu/screens"
printf gba > "$PROGRAMS/GBARunner3.nds"
printf gb > "$PROGRAMS/gameyob.nds"
printf nine > "$PROGRAMS/menu/picoLoader9.bin"
printf seven > "$PROGRAMS/menu/picoLoader7.bin"
printf screens > "$PROGRAMS/menu/screens/screens.bin"

new_card() {
    card="$work/card"
    rm -rf "$card"
    mkdir -p "$card/Games/GB" "$card/_pico" "$card/_slot"
    printf save > "$card/Games/GB/a.sav"
    printf 'volume=low' > "$card/_slot/settings.txt"
    printf original > "$card/_picoboot.nds"
}

new_card
tools/install.sh "$card" >/dev/null || fail "first install failed"
holds "$card/pico-launcher.nds" original "original not kept"
cmp -s "$card/_picoboot.nds" "$LAUNCHER" || fail "launcher not installed"
holds "$card/_slot/gameyob.nds" gb "programs not copied"
holds "$card/_slot/menu/picoLoader7.bin" seven "menu not copied"
holds "$card/_slot/menu/screens/screens.bin" screens "menu screens not copied"

printf 'ds-carousel-launcher two' > "$LAUNCHER"
tools/install.sh "$card" >/dev/null || fail "second install failed"
holds "$card/pico-launcher.nds" original "original replaced by second install"
cmp -s "$card/_picoboot.nds" "$LAUNCHER" || fail "launcher not updated"
[ -z "$(find "$card" -name '*.new')" ] || fail "temporary files left"

printf 'someone else' > "$card/_picoboot.nds"
before=$(snapshot "$card")
if tools/install.sh "$card" >/dev/null 2>&1; then fail "replaced an unknown launcher"; fi
[ "$before" = "$(snapshot "$card")" ] || fail "changed a card it refused"

new_card
cp "$card/_picoboot.nds" "$card/pico-launcher.nds"
tools/install.sh "$card" >/dev/null || fail "interrupted install did not resume"
holds "$card/pico-launcher.nds" original "resuming lost the original"
cmp -s "$card/_picoboot.nds" "$LAUNCHER" || fail "resuming did not install"

new_card
rm "$card/_picoboot.nds"
before=$(snapshot "$card")
if tools/install.sh "$card" >/dev/null 2>&1; then fail "installed without _picoboot.nds"; fi
[ "$before" = "$(snapshot "$card")" ] || fail "changed a card it refused"

new_card
if tools/install.sh "$card" --undo >/dev/null 2>&1; then fail "undid nothing"; fi
holds "$card/_picoboot.nds" original "undo damaged a fresh card"
tools/install.sh "$card" >/dev/null
before=$(cd "$card" && find _slot Games -type f -exec cksum {} + | sort)
tools/install.sh "$card" --undo >/dev/null || fail "undo failed"
holds "$card/_picoboot.nds" original "original not restored"
[ ! -e "$card/pico-launcher.nds" ] || fail "second copy left after undo"
[ "$before" = "$(cd "$card" && find _slot Games -type f -exec cksum {} + | sort)" ] || fail "undo touched games or settings"

new_card
tools/install.sh "$card" >/dev/null
printf 'newer Pico Launcher' > "$card/_picoboot.nds"
before=$(snapshot "$card")
if tools/install.sh "$card" --undo >/dev/null 2>&1; then fail "undo replaced an unknown launcher"; fi
[ "$before" = "$(snapshot "$card")" ] || fail "undo changed a card it refused"

new_card
rm "$PROGRAMS/menu/screens/screens.bin"
before=$(snapshot "$card")
if tools/install.sh "$card" >/dev/null 2>&1; then fail "installed without the menu screens"; fi
[ "$before" = "$(snapshot "$card")" ] || fail "changed a card it refused"

echo "install ok"
