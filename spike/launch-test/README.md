# Launch test and patches

The launch test was a first try at starting DS, GBA, GBC and GB games and coming back. The launcher has replaced it, but `patches/` and `sdcard/` are still in use.

`make` in `skylyrac/blocksds:slim-latest` builds the test.

`tools/install.sh` copies the emulators and DS menu from `sdcard/_slot`. It isn't in Git, because GBARunner3 has no license that lets us share it.

## Building the emulators and DS menu

Run `tools/menu.sh` first. It makes `build/menu/` and `_slot/menu/screens/screens.bin`.

| Project | Commit | Image | Command |
|---|---|---|---|
| GBARunner3 | `ecaa817` | `devkitpro/devkitarm:20241104` | `make -C code` |
| GameYob | `db090e1` (`v0.5-hotfix`) | `devkitpro/devkitarm:20241104` | `make gameyob.nds` |
| DSInGameMenu | `0bb7d4e` | `skylyrac/blocksds:slim-v1.20.0` | `make PICO_PLATFORM=DSPICO` in `source/` |

GBARunner3 is patched with a script instead of `git apply`:

```
node builder/edits.mjs apply GBARUNNER3 spike/launch-test/patches/gbarunner3-exit.edits
```

GameYob and DSInGameMenu use the menu code in this repository, so mount it when you build them:

| Folder | In GameYob | In DSInGameMenu |
|---|---|---|
| `core/` | `arm9/slot` | `source/slot` |
| `build/menu/` | `arm9/skin` | `source/skin` |

From DSInGameMenu, copy `picoLoader7.bin` to `_slot/menu/`, and `picoLoader9_DSPICO.bin` to `_slot/menu/picoLoader9.bin`.

If the version of `screens.bin` changes, build and install the launcher, GameYob and DSInGameMenu together.

## Making a release

```
tools/release.sh v0.1.0
```

This makes `build/release/slot-pico-v0.1.0.zip` from `launcher/launcher.nds`, `sdcard/_slot` and Pico Loader Enhanced v1.1.0. It leaves GBARunner3 out.

## Shelved

`patches/usb.patch` was a try at installing builds over USB, for the `mass-storage` example in `LNH-team/dspico-usb-examples` `651084b`. It connected twice on a New 2DS XL, then stopped connecting.
