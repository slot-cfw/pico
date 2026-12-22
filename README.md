# DS Pico launcher

A cart carousel for the DS Pico flashcart. It starts DS, GBA, GBC and GB games on a real Nintendo DS, with the carts, labels and sounds of [slot](https://github.com/slot-cfw/slot). The guide for players is in `site/`, for https://pico.slot-cfw.fyi.

## Controls

| Button | Action |
|---|---|
| Left, Right | Choose a cart |
| L, R | Change system |
| A | Play. Keep holding it to start a GB or GBC game without its automatic state |
| Start | Settings |
| L+R+Y, held in a game | Eject |
| L+R+X, in a DS, GB or GBC game | Menu |

DS save states are off until NDS States is turned on in Settings, under Experimental Settings. A DS state only loads on the kind of console that made it.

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

The card needs Pico Launcher and Pico Loader Enhanced v1.1.0 in `_pico/`, and a GBA BIOS at `_gba/bios.bin`. The patched emulators and DS menu are not in this repository. `spike/launch-test/README.md` says how to build them, and `install.sh` takes them from `spike/launch-test/sdcard/_slot`. GBARunner3 can also be made in a browser with the page in `builder/`.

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
| `_slot/states/` | DS save states |
| `_slot/*.txt` | Settings and the last game played |

## The site

```
pip install zensical==0.0.71
zensical serve -f site/zensical.toml
site/film/record.sh settings
```

`record.sh` draws the clips with the launcher's own code. Name the clips to record, or none for all of them. It needs `ffmpeg` and a folder laid out like a card, set with `CARD`. Labels in that folder must be freshly converted, or the carts show an old style. Record the clips again when a screen changes.

The Builder page is copied in from `builder/`; see its README. `.github/workflows/pages.yml` publishes the site when `main` is pushed.

## Licenses

`licenses/` has the licenses of the projects whose code is quoted here or in the patches.
