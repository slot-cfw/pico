#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/tests
names=${1:-$(ls tests/*_test.c | sed 's|tests/||; s|_test.c||')}
for name in $names; do
    cc -std=c11 -D_DARWIN_C_SOURCE -D_DEFAULT_SOURCE -Wall -Wextra -Werror -g -O1 \
        -fsanitize=address,undefined -fno-sanitize-recover=all \
        -Icore -Itests "tests/${name}_test.c" core/*.c -o "build/tests/$name"
    "build/tests/$name"
    echo "$name ok"
done
