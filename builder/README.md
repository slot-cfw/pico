# Builder

A page that builds the patched GBARunner3 in the visitor's browser. It downloads the source from its official GitHub repository, applies `spike/launch-test/patches/gbarunner3-exit.edits`, and runs GCC and the other tools as WebAssembly. No GBARunner3 code or binary is served by the site.

```
bash builder/tools/build.sh build/gba-tools
node builder/bundle.mjs build/gba-tools/out site/docs
```

`build.sh` needs Docker on an ARM computer. The pages workflow runs both commands, keeps the tools in the Actions cache, and stops if the page does not make the expected file. Edit the page in `builder/page`; `bundle.mjs` overwrites the copies in `site/docs`.

After changing GBARunner3, write the edits again from its source tree. The file never holds GBARunner3's own lines, so do not replace it with a normal patch.

```
node builder/edits.mjs make GBARUNNER3 spike/launch-test/patches/gbarunner3-exit.edits
```

`source.json` lists the source files with their checksums and the checksum the finished file must have. `plan.json` is the recorded list of tool runs. Both must be made again when the edits add or remove files or change includes, or when the GBARunner3 version changes.

```
node --test builder/tests/engine.test.mjs
node builder/tests/try.mjs site/public none 60 BROWSER URL
```

`try.mjs` runs the whole page in a browser. `none` can be `busy`, `source`, `once` or `network` to test a failure.
