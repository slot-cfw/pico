# Storage Reference

## The folders

| Path | What's in it |
| --- | --- |
| `Games/NDS`, `Games/GBA`, `Games/GBC`, `Games/GB` | Your games and their saves |
| `Labels/` | Your cart labels |
| `_picoboot.nds` | slot pico |
| `pico-launcher.nds` | The original Pico Launcher |
| `_pico/` | Pico Loader, which starts games |
| `_gba/bios.bin` | Your GBA BIOS |
| `_slot/` | Everything else slot pico needs or makes |

## Games

| Folder | Takes |
| --- | --- |
| `Games/NDS` | `.nds` |
| `Games/GBA` | `.gba` |
| `Games/GBC` | `.gbc`, `.gb` |
| `Games/GB` | `.gb`, `.gbc` |

The folder decides which shelf a game goes on. Put games right in it, because slot pico doesn't look inside subfolders.

## Saves and states

| What | Where |
| --- | --- |
| Game saves | Next to the game, as `<game>.sav` |
| Save backups | `_slot/backups/<system>/` |
| DS save states | `_slot/states/<game>.rts`, with all four slots in one file |
| GBC and GB save states | Next to the game, as `<game>.ys0` to `<game>.ys3` |
| GBC and GB automatic state | Next to the game, as `<game>.yss` |

If you rename a game, rename its save and states to match.

## Restoring a backup

`_slot/backups/` holds up to two copies of each save: `<game>.sav` is the newest and `<game>.previous.sav` the one before it.

Copy the one you want next to the game and name it `<game>.sav`.

## Inside `_slot`

| Path | What it holds |
| --- | --- |
| `GBARunner3.nds`, `gameyob.nds` | The GBA and Game Boy emulators |
| `menu/` | The DS in-game menu |
| `labels/`, `art/` | Converted labels, box art and logos |
| `settings.txt` | Your settings |
| `last.txt` | The cart you were last on |
| `told.txt` | Games you've been told can't eject |
