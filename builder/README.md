# Builder

A page that builds the patched GBARunner3 in the visitor's browser. It downloads the source from GitHub, applies `spike/launch-test/patches/gbarunner3-exit.edits` and runs GCC and the other tools as WebAssembly. The site never serves GBARunner3's code or a built copy.

```
bash builder/tools/build.sh build/gba-tools
node builder/bundle.mjs build/gba-tools/out site/docs
```

`build.sh` needs Docker on an ARM computer. The pages workflow runs both commands and stops if the page makes the wrong file.

Edit the page in `builder/page`. `bundle.mjs` overwrites the copies in `site/docs`.

## Changing GBARunner3

Write the edits from your GBARunner3 source tree:

```
node builder/edits.mjs make GBARUNNER3 spike/launch-test/patches/gbarunner3-exit.edits
```

GBARunner3 has no license, so don't commit a normal patch. It would include GBARunner3's own code.

`source.json` lists the source files and the checksum of the finished file. `plan.json` lists the tool runs. Make both again if you add or remove files, change includes or move to another GBARunner3 version.

## Testing

```
node --test builder/tests/engine.test.mjs
node builder/tests/try.mjs site/public none 60 BROWSER URL
```

`try.mjs` runs the whole page in a browser. Replace `none` with `busy`, `source`, `once` or `network` to test a failure.
