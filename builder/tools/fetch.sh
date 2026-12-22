#!/bin/bash
set -e
W="$1"
G=https://ftp.gnu.org/gnu
D=https://github.com/devkitPro
get() { mkdir -p "$W/dl/$1/x"; curl -fsSL --retry 5 --retry-all-errors "$2" -o "$W/dl/$1/$3"; }
get gcc $G/gcc/gcc-14.2.0/gcc-14.2.0.tar.xz a.tar.xz
get binutils $G/binutils/binutils-2.43.1.tar.xz a.tar.xz
get gmp $G/gmp/gmp-6.3.0.tar.xz a.tar.xz
get mpfr $G/mpfr/mpfr-4.2.1.tar.xz a.tar.xz
get mpc $G/mpc/mpc-1.3.1.tar.gz a.tar.gz
get buildscripts $D/buildscripts/archive/refs/tags/devkitARM_r65.tar.gz a.tar.gz
get general-tools $D/general-tools/archive/refs/tags/v1.4.4.tar.gz a.tar.gz
get grit $D/grit/archive/refs/tags/v0.9.2.tar.gz a.tar.gz
get ndstool $D/ndstool/archive/refs/tags/v2.3.1.tar.gz a.tar.gz
get xz-embedded https://github.com/tukaani-project/xz-embedded/archive/refs/tags/v2024-12-30.tar.gz a.tar.gz
(cd "$W"; shasum -a 256 -c -) < "$(dirname "$0")/checksums.txt"
for a in "$W"/dl/*/a.tar.*; do tar -xf "$a" -C "$(dirname "$a")/x"; done
I=devkitpro/devkitarm@sha256
copy() {
id=$(docker create $3 "$1" true)
mkdir -p "$W/$2"
for d in devkitARM libnds; do docker cp -q "$id:/opt/devkitpro/$d" "$W/$2/$d"; done
docker rm "$id" > /dev/null
}
copy ${TOOLCHAIN:-$I:a998edf6b06416b5c053edbcd879abfa22b1b88e9cd3f267f5c4ee9fec71a93a} devkit
copy $I:94777d18e39d7240c3b18bea817bd5dbf14feb9377aab68dd10cad210030cf82 target "--platform linux/arm64"
cut -c67- "$(dirname "$0")/sysroot.sha256" | while read -r f; do
mkdir -p "$W/$(dirname "$f")"
cp "$W/target/${f#sysroot/}" "$W/$f"
done
(cd "$W"; shasum -a 256 -c --quiet -) < "$(dirname "$0")/sysroot.sha256"
rm -rf "$W/target"
