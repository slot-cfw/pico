---
hide:
  - navigation
  - toc
---

# Updating slot pico

<div class="install-steps" markdown>

1.  Download the latest release
    { .step-title role="heading" aria-level="3" }

    Get the zip from the [latest release](https://github.com/slot-cfw/pico/releases/latest) on GitHub.

2.  Copy it onto the card
    { .step-title role="heading" aria-level="3" }

    Unzip it, copy everything inside to the root of the card and replace the files that are there.

    !!! warning "Don't rename anything"

        Leave `pico-launcher.nds` alone. It's already the original Pico Launcher.

    !!! warning "On a Mac, choose Merge"

        Hold <kbd>Option</kbd> while you drag the folders over, then pick Merge. Replace deletes everything already in them, including your save states and settings.

3.  Update the GBA files
    { .step-title role="heading" aria-level="3" }

    If the release notes say GBARunner3 changed, make a new one with the [GBARunner3 Builder](builder.md) and replace the one in `_slot/`.

</div>
