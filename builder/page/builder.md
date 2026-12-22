---
hide:
  - navigation
  - toc
---

# Builder

GBA games need [GBARunner3](https://github.com/Gericom/GBARunner3), changed so that ejecting takes you back to the shelf. It has no license that lets me share a copy, so this page makes one in your browser.

<link rel="stylesheet" href="assets/builder/builder.css">

<div id="gba-builder" aria-live="polite">
  <p data-builder="problem" data-for="failed"></p>
  <button class="btn" type="button" data-builder="make" data-for="ready failed">Make GBARunner3.nds</button>
  <p data-for="ready">This downloads about 15 MB and can take a few minutes on an older computer.</p>
  <p data-builder="status" data-for="working"></p>
  <progress data-builder="bar" data-for="working" max="100" value="0" aria-label="Progress"></progress>
  <p data-for="working">Keep this page open until it's done.</p>
  <a class="btn" download="GBARunner3.nds" data-builder="save" data-for="done">Save GBARunner3.nds</a>
  <p data-for="done">Put it in <code>_slot/</code> on your card.</p>
  <noscript>The Builder needs JavaScript.</noscript>
</div>

<script type="module" src="assets/builder/main.mjs"></script>

You also need your own GBA BIOS at `_gba/bios.bin`. See [Installing](installing.md) for the rest.

[Licenses and source](builder-tools.md) for the tools this page runs.
