---
hide:
  - navigation
  - toc
---

# Installing slot pico

You need a DS Pico that already starts Pico Launcher, and its SD card in your computer. If yours isn't set up yet, follow the [DS Pico guide](https://github.com/LNH-team/dspico/blob/HEAD/GUIDE.md) first.

!!! warning "Back up your card"

    Copy your games and saves to your computer before you start.

<div class="install-steps" markdown>

1.  Keep Pico Launcher
    { .step-title role="heading" aria-level="3" }

    On the card, rename `_picoboot.nds` to `pico-launcher.nds`.

    You can still open it from Settings, and you'll need it if you ever want to uninstall.

2.  Download the latest release
    { .step-title role="heading" aria-level="3" }

    Get the zip from the [latest release](https://github.com/slot-cfw/slot-pico/releases/latest) on GitHub.

3.  Copy it onto the card
    { .step-title role="heading" aria-level="3" }

    Unzip it and copy everything inside to the root of the card. Replace files when your computer asks.

4.  Add the GBA files
    { .step-title role="heading" aria-level="3" }

    Skip this step if you don't play GBA games.

    Open the [Builder](builder.md), save the `GBARunner3.nds` it makes and put it in `_slot/`. Then put your own GBA BIOS at `_gba/bios.bin`.

5.  Add your games
    { .step-title role="heading" aria-level="3" }

    Drop your legally obtained ROM files into `Games/NDS`, `Games/GBA`, `Games/GBC` and `Games/GB`.

    !!! warning "ROMs must be unzipped!"

        slot pico does not read `.zip` or `.7z` files.

6.  Put the card back and turn it on
    { .step-title role="heading" aria-level="3" }

    Start the DS Pico from your console's menu. You should land on the shelf.

</div>

Want labels and box art? See [Customization](guide/customizing.md).

## Uninstalling

Delete `_picoboot.nds`, then rename `pico-launcher.nds` back to `_picoboot.nds`. Pico Launcher opens at startup again, and your games and saves stay where they are.
