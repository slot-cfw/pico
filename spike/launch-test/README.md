# Launch test and patches

The launch test proved that slot can start DS, GBA, GBC and GB games on a DS Pico and come back. The launcher has replaced it. `patches/` and `sdcard/` are still in use.

- `make` inside `skylyrac/blocksds:slim-latest` builds `slot-launch-test.nds`.
- `sdcard/` holds the built emulators and DS menu that `tools/install.sh` copies to the card. It is not in Git: GBARunner3 has no license that allows sharing it.

`patches/` holds our changes to other projects. The emulators are built with `devkitpro/devkitarm:20241104`:

- GBARunner3 `ecaa817`: `node builder/edits.mjs apply GBARUNNER3 spike/launch-test/patches/gbarunner3-exit.edits`, then `make -C code`
- GameYob `db090e1` (branch `v0.5-hotfix`): `make gameyob.nds`, with `core/` mounted as `arm9/slot` and `build/menu/` as `arm9/skin`. Run `tools/menu.sh` first.
- DSInGameMenu `0bb7d4e`, the DS game menu: `make PICO_PLATFORM=DSPICO` in `source/` with `skylyrac/blocksds:slim-v1.20.0`, with `core/` mounted as `source/slot` and `build/menu/` as `source/skin`. `picoLoader7.bin` and `picoLoader9_DSPICO.bin` go to `_slot/menu/`, the second as `picoLoader9.bin`.

`tools/menu.sh` also writes `_slot/menu/screens/screens.bin`. When its version changes, build and install the launcher, GameYob and DSInGameMenu together.

GBARunner3 has no license, so `gbarunner3-exit.edits` holds only positions and the lines we add, never its own code. Write it with `edits.mjs make`, not `git diff`. The licenses of the other projects are in `licenses/`; `picoLoader7.h` is from Pico Loader.

`patches/usb.patch` is a shelved try at installing builds over USB, for the `mass-storage` example in `LNH-team/dspico-usb-examples` `651084b`. It connected twice on a New 2DS XL, then stopped connecting.
