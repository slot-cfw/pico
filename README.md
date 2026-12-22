# slot pico

A cart carousel for the DS Pico flashcart. It plays DS, GBA, GBC and GB games on a real Nintendo DS, with the carts, labels and sounds of [slot](https://github.com/slot-cfw/slot).

The [user guide](site/docs/guide/controls.md) covers the controls, settings and what goes where on the card.

## Building

You need the slot repository next to this one.

```
docker run --rm -v "$PWD":/w -w /w/launcher skylyrac/blocksds:slim-latest make
tests/run.sh
tests/build_test.sh
tests/install_test.sh
cargo test --manifest-path tools/labels/Cargo.toml
```

`labels assets launcher/arm9/data` makes the fonts, table, slots and plain carts again.

## Installing

The card needs Pico Launcher and Pico Loader Enhanced v1.1.0 in `_pico/`. GBA games also need a BIOS at `_gba/bios.bin`.

Build the emulators and DS menu first. The steps are in the [patches README](spike/launch-test/README.md).

```
tools/install.sh /Volumes/CARD
cargo run --release --manifest-path tools/labels/Cargo.toml -- card /Volumes/CARD
```

The second command converts labels and downloads box art. Run it again after adding games or labels.

`tools/install.sh /Volumes/CARD --undo` puts Pico Launcher back.

## The site

```
pip install zensical==0.0.71
zensical serve -f site/zensical.toml
site/film/record.sh settings
```

`record.sh` records the clips with the launcher's own drawing code. Name the ones you want, or none for all of them. It needs `ffmpeg` and a sample card folder, set with `CARD`. Convert the labels in that folder first or the carts will look out of date.

The Builder page comes from [`builder/`](builder/README.md). Pushing `main` publishes the site.

## Licenses

`licenses/` covers the other projects whose code is in this repository or quoted in the patches.
