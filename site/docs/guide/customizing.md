# Customization

## Cart labels

Drop a `.png` into `Labels/` with the same name as the ROM.

e.g. `Labels/GBA/Metroid Fusion.png` goes with `Games/GBA/Metroid Fusion.gba`.

| System | Folder |
| --- | --- |
| Nintendo DS | `Labels/NDS` |
| Game Boy Advance | `Labels/GBA` |
| Game Boy Color | `Labels/GBC` |
| Game Boy | `Labels/GB` |

These are the same folders slot uses, so labels you've already made carry over. You can make GBA, GBC and GB labels in the [Cart Studio](https://studio.slot-cfw.fyi).

## Cart shells

`Labels/cart_shell.txt` sets shell colors, with one game per line. It's the same file slot uses. See [Cart shells](https://slot-cfw.fyi/guide/customizing/#cart-shells) in slot's guide.

## Getting them onto your DS

Labels are too big for a DS to open quickly, so the `labels` tool shrinks them on your computer. It comes with the [release](https://github.com/slot-cfw/slot-pico/releases/latest).

With the card in your computer, open a terminal and give the tool the card's path:

```
labels card /Volumes/CARD
```

It also downloads box art and logos for the games on the card. Games are matched by a checksum worked out on your computer, and only the matching pictures are requested.

Run it again whenever you add games or labels. It only redoes what changed.

Without this step, games show a plain cart and their title.
