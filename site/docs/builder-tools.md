---
hide:
  - navigation
  - toc
---

# Builder tools

The [Builder](builder.md) runs these tools in your browser. They were compiled to WebAssembly with Emscripten 4.0.10, using the [scripts and changes in this repository](https://github.com/slot-cfw/slot-pico/tree/main/builder/tools).

| Tool | Source | License |
|---|---|---|
| GCC 14.2.0, with devkitARM r65's changes | [GCC](https://ftp.gnu.org/gnu/gcc/gcc-14.2.0/gcc-14.2.0.tar.xz), [devkitARM](https://github.com/devkitPro/buildscripts/archive/refs/tags/devkitARM_r65.tar.gz) | [GPL 3](assets/builder/licenses/gpl-3.txt), [runtime exception](assets/builder/licenses/gcc-runtime-exception.txt) |
| GNU Binutils 2.43.1 | [Binutils](https://ftp.gnu.org/gnu/binutils/binutils-2.43.1.tar.xz) | [GPL 3](assets/builder/licenses/gpl-3.txt) |
| GMP 6.3.0, MPFR 4.2.1, MPC 1.3.1 | [GMP](https://ftp.gnu.org/gnu/gmp/gmp-6.3.0.tar.xz), [MPFR](https://ftp.gnu.org/gnu/mpfr/mpfr-4.2.1.tar.xz), [MPC](https://ftp.gnu.org/gnu/mpc/mpc-1.3.1.tar.gz) | [LGPL 3](assets/builder/licenses/lgpl-3.txt) |
| ndstool 2.3.1 | [ndstool](https://github.com/devkitPro/ndstool/archive/refs/tags/v2.3.1.tar.gz) | [GPL 3](assets/builder/licenses/gpl-3.txt) |
| grit 0.9.2, reading images with libpng | [grit](https://github.com/devkitPro/grit/archive/refs/tags/v0.9.2.tar.gz), [libpng](http://www.libpng.org/pub/png/libpng.html) | [GPL 2](assets/builder/licenses/grit-gpl-2.txt), [MIT](assets/builder/licenses/grit-mit.txt) |
| bin2s 1.4.4 | [general-tools](https://github.com/devkitPro/general-tools/archive/refs/tags/v1.4.4.tar.gz) | MIT |
| XZ Embedded 2024-12-30 | [XZ Embedded](https://github.com/tukaani-project/xz-embedded/archive/refs/tags/v2024-12-30.tar.gz) | [0BSD](assets/builder/licenses/xz-embedded.txt) |
| Pico Loader Enhanced header, part of our changes | [pico-loader](https://github.com/rasalopa/pico-loader) | [zlib](assets/builder/licenses/pico-loader.txt) |
| libnds 1.8.3 | [libnds](https://github.com/devkitPro/libnds) | [zlib](assets/builder/licenses/libnds.txt) |
| Startup files and linker scripts 1.2.6 | [devkitarm-crtls](https://github.com/devkitPro/devkitarm-crtls) | [MPL 2.0](https://mozilla.org/MPL/2.0/) |
| newlib 4.4.0 | [newlib](https://sourceware.org/newlib/) | [Several permissive licenses](https://sourceware.org/newlib/COPYING.NEWLIB) |
