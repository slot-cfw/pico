#!/bin/bash
set -e
mkdir -p /b/small
cd /b/small
L="-O2 -sALLOW_MEMORY_GROWTH -sSTACK_SIZE=8MB -sMODULARIZE -sEXPORT_NAME=createTool -sINVOKE_RUN=0 -sFORCE_FILESYSTEM -sEXIT_RUNTIME=1 -sEXPORTED_RUNTIME_METHODS=FS,callMain -sENVIRONMENT=web,worker,node"
emcc $L -DPACKAGE_STRING='"general-tools 1.4.4"' -DPACKAGE_VERSION='"1.4.4"' /d/dl/general-tools/x/general-tools-1.4.4/bin2s.c -o bin2s.js
N=/d/dl/ndstool/x/ndstool-2.3.1/source
emcc $L -c -x c $N/compile_date.c -o cd.o
emcc $L -c -x c $N/default_icon.c -o di.o
emcc $L -c -x c $N/loadme.c -o lm.o
em++ $L -DPACKAGE_VERSION='"2.3.1"' $N/*.cpp cd.o di.o lm.o -o ndstool.js
G=/d/dl/grit/x/grit-0.9.2
S=/d/scripts/fishim
SRC=$(ls $G/cldib/*.cpp | grep -vE 'test|pcx|tga|png|bmp|img|_pal')
LG=$(ls $G/libgrit/*.cpp | grep -vE 'grit_(huff|lz|rle)')
em++ $L -sUSE_LIBPNG -DPACKAGE_VERSION='"0.9.2"' -I$S -I$G/cldib -I$G/libgrit -I$G/extlib -I$G $SRC $LG $G/srcgrit/*.cpp $G/extlib/fi.cpp $S/fishim.cpp -o grit.js
ls -l *.js *.wasm
