#!/bin/bash
set -e
export PATH=/d/devkit/devkitARM/bin:$PATH
mkdir -p /b/src /b/host
cd /b/src
for p in gmp:gmp-6.3.0 mpfr:mpfr-4.2.1 mpc:mpc-1.3.1; do n=${p%%:*}; [ -d $n ] || cp -a /d/dl/$n/x/${p##*:} $n; done
if [ ! -d gcc ]; then cp -a /d/dl/gcc/x/gcc-14.2.0 gcc.tmp; (cd gcc.tmp && patch -p1 < /d/dl/buildscripts/x/buildscripts-devkitARM_r65/dkarm-eabi/patches/gcc-14.2.0.patch); mv gcc.tmp gcc; fi
H="--host=wasm32-unknown-emscripten --build=$(uname -m)-unknown-linux-gnu"
for n in gmp mpfr mpc; do
[ -f /b/host/$n.ok ] && continue
mkdir -p /b/$n; cd /b/$n
X="--with-gmp=/b/host --with-mpfr=/b/host"
[ $n = gmp ] && X="--disable-assembly"
[ $n = mpfr ] && X="--with-gmp=/b/host"
CC_FOR_BUILD=gcc CFLAGS=-O2 emconfigure ../src/$n/configure $H --prefix=/b/host --disable-shared --enable-static $X
emmake make -j4 MAKEINFO=true
emmake make install MAKEINFO=true
touch /b/host/$n.ok
done
mkdir -p /b/gcc
cd /b/gcc
F="-O2 -DNDEBUG -Wno-error -DHAVE_PSIGNAL=1"
L="-O2 -sALLOW_MEMORY_GROWTH -sSTACK_SIZE=16MB -sINITIAL_MEMORY=64MB -sMODULARIZE -sEXPORT_NAME=createTool -sINVOKE_RUN=0 -sFORCE_FILESYSTEM -sEXIT_RUNTIME=1 -sEXPORTED_RUNTIME_METHODS=FS,callMain -sENVIRONMENT=web,worker,node -sMAXIMUM_MEMORY=4GB"
[ -f Makefile ] || CC_FOR_BUILD=gcc CXX_FOR_BUILD=g++ CFLAGS="$F" CXXFLAGS="$F" emconfigure ../src/gcc/configure $H --target=arm-none-eabi --enable-languages=c,c++ --with-gnu-as --with-gnu-ld --with-gcc --with-march=armv4t --enable-poison-system-directories --enable-interwork --enable-multilib --enable-threads --disable-nls --disable-debug --disable-libssp --disable-plugin --disable-lto --with-newlib --prefix=/opt/devkitpro/devkitARM --disable-tm-clone-registry --disable-__cxa_atexit --with-pkgversion="devkitARM release 65" --without-isl --without-zstd --with-gmp=/b/host --with-mpfr=/b/host --with-mpc=/b/host
emmake make -j4 MAKEINFO=true all-build-libiberty all-build-libcpp all-build-fixincludes all-libiberty all-libcpp all-libdecnumber all-zlib all-libbacktrace all-libcody all-fixincludes
emmake make MAKEINFO=true configure-gcc
cd gcc; mkdir -p build
time emmake make -j4 MAKEINFO=true CC_FOR_BUILD=gcc CXX_FOR_BUILD=g++ LDFLAGS="$L" cc1 cc1plus
ls -l cc1* 
