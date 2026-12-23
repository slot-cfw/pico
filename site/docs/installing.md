---
hide:
  - navigation
  - toc
---

# Installing slot pico

You need a DS Pico that already starts Pico Launcher.

If yours isn't set up yet, follow the [DS Pico guide](https://github.com/LNH-team/dspico/blob/HEAD/GUIDE.md) first.

!!! warning "Back up your card"

    Please back up your games and saves to your computer before you start.

<div class="install-steps" markdown>

1.  Insert the DS Pico SD card into your computer
    { .step-title role="heading" aria-level="3" }

2.  Keep Pico Launcher
    { .step-title role="heading" aria-level="3" }

    On the card, rename `_picoboot.nds` to `pico-launcher.nds`.

3.  Download the latest release
    { .step-title role="heading" aria-level="3" }

    Get the zip from the [latest release](https://github.com/slot-cfw/pico/releases/latest) on GitHub.

4.  Copy it onto the card
    { .step-title role="heading" aria-level="3" }

    Unzip and copy everything to the root of the SD Card. 

    Replace any files that are already there.

    !!! warning "On a Mac, choose Merge"

        Hold <kbd>Option</kbd> while you drag the folders over, then pick Merge. Replace deletes everything already in them, including Pico Launcher's files.

5.  Add the GBA files
    { .step-title role="heading" aria-level="3" }

    Skip this step if you don't play GBA games.

    Open the [GBARunner3 Builder](builder.md) and save the `GBARunner3.nds` it makes. 

    Put it in `_slot/` and your own legally obtained GBA BIOS at `_gba/bios.bin`.

6.  Add your games
    { .step-title role="heading" aria-level="3" }

    Drop your legally obtained ROMs into the folder for each system.

    | System | Folder | File Type |
    | --- | --- | --- |
    | Nintendo DS | `Games/NDS` | `.nds` |
    | Game Boy Advance | `Games/GBA` | `.gba` |
    | Game Boy Color | `Games/GBC` | `.gbc` |
    | Game Boy | `Games/GB` | `.gb` |

    !!! warning "ROMs must be unzipped!"

        slot pico does not read `.zip` or `.7z` files.

7.  Add cart labels
    { .step-title role="heading" aria-level="3" }

    Open [Cart Studio](https://studio.slot-cfw.fyi) and choose your SD card. It finds the labels and box art for your games and saves them to the card.

    Do this again whenever you add games.

8.  Put the card back and turn it on
    { .step-title role="heading" aria-level="3" }

    Start the DS Pico from your console's menu. You should land on the shelf.

</div>

## Uninstalling

Delete `_picoboot.nds`, then rename `pico-launcher.nds` back to `_picoboot.nds`.
