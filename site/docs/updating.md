---
hide:
  - navigation
  - toc
---

# Updating slot pico

<div class="install-steps" markdown>

1.  Download the latest release
    { .step-title role="heading" aria-level="3" }

    Get the zip from the [latest release](https://github.com/slot-cfw/slot-pico/releases/latest) on GitHub.

2.  Copy it onto the card
    { .step-title role="heading" aria-level="3" }

    Unzip it, copy everything inside to the root of the card and replace the files that are there.

    !!! warning "Don't rename anything this time"

        `pico-launcher.nds` is already the original Pico Launcher. Leave it alone.

3.  Update the GBA files
    { .step-title role="heading" aria-level="3" }

    If the release notes say GBARunner3 changed, make a new one with the [Builder](builder.md) and replace the one in `_slot/`.

</div>

Updating doesn't touch your games, saves, save states, labels or settings.
