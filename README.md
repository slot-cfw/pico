# DS Pico launcher

A cart carousel for the DS Pico flashcart. It starts DS, GBA, GBC and GB games on a real Nintendo DS, with the carts, labels and sounds of [slot](https://github.com/slot-cfw/slot).

## Controls

| Button | Action |
|---|---|
| Left, Right | Choose a cart |
| L, R | Change system |
| A | Play. Keep holding it to start a GB or GBC game without its automatic state |
| Start | Settings |
| L+R+Y, held in a game | Eject |
| L+R+X, in a DS, GB or GBC game | Menu |

## Building

The slot repository must sit beside this one.

```
docker run --rm -v "$PWD":/w -w /w/launcher skylyrac/blocksds:slim-latest make
tests/run.sh
tests/build_test.sh
tests/install_test.sh
cargo test --manifest-path tools/labels/Cargo.toml
```

`labels assets launcher/arm9/data` regenerates the fonts, the table, the slots and the plain carts.

## Installing

The card needs Pico Launcher and Pico Loader Enhanced v1.1.0 in `_pico/`, and a GBA BIOS at `_gba/bios.bin`. The patched emulators and DS menu are described in `spike/launch-test/README.md` and are not in this repository.

```
tools/install.sh /Volumes/CARD
cargo run --release --manifest-path tools/labels/Cargo.toml -- card /Volumes/CARD
```

Run the second command again after adding games or labels. Labels are read from `Labels/` on the card, laid out as slot does. Box art and logos are downloaded from the art server slot uses, matched by checksum on your computer; only the matching pictures are requested. Without this step, games show a plain cart and their title.

`tools/install.sh /Volumes/CARD --undo` makes Pico Launcher open at startup again.

## On the card

| Path | Contents |
|---|---|
| `_picoboot.nds` | This launcher |
| `pico-launcher.nds` | The original Pico Launcher |
| `Games/NDS`, `GBA`, `GBC`, `GB` | Games and their saves |
| `_slot/labels/` | Converted carts |
| `_slot/art/` | Converted box art and logos |
| `_slot/backups/` | The two latest versions of each save |
| `_slot/*.txt` | Settings and the last game played |
