ARG TAG=4.0.10
FROM emscripten/emsdk:$TAG
RUN apt-get update && apt-get install -y --no-install-recommends m4 texinfo flex bison file autoconf automake pkg-config xz-utils && rm -rf /var/lib/apt/lists/*
