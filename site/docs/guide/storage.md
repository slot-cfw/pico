# Storage Reference

## Games

| Folder | Takes |
| --- | --- |
| `Games/NDS` | `.nds` |
| `Games/GBA` | `.gba` |
| `Games/GBC` | `.gbc`, `.gb` |
| `Games/GB` | `.gb`, `.gbc` |

The folder decides which shelf a game goes on. slot pico doesn't look inside subfolders.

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

In `_slot/backups/`, `<game>.sav` is the newest copy and `<game>.previous.sav` is the one before it.

Copy the one you want next to the game and name it `<game>.sav`.

## Everything else

| Path | What's in it |
| --- | --- |
| `Labels/` | Your cart labels |
| `_picoboot.nds` | slot pico |
| `pico-launcher.nds` | The original Pico Launcher |
| `_pico/` | Pico Loader, which starts games |
| `_gba/bios.bin` | Your GBA BIOS |
| `_slot/GBARunner3.nds` | The GBA emulator |
| `_slot/gameyob.nds` | The GBC and GB emulator |
| `_slot/menu/` | The DS in-game menu |
| `_slot/labels/`, `_slot/art/` | Converted labels, box art and logos |
| `_slot/settings.txt` | Your settings |
| `_slot/last.txt` | The cart you were last on |
| `_slot/told.txt` | Games you've been told can't eject |
