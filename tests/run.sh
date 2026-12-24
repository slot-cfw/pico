#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/tests
names=${1:-$(ls tests/*_test.c | sed 's|tests/||; s|_test.c||')}
printf '%s\n' $names | xargs -P 4 -n 1 sh -c '
    ${CC:-cc} -std=c11 -D_DARWIN_C_SOURCE -D_DEFAULT_SOURCE -Wall -Wextra -Werror -g -O1 \
        -fsanitize=address,undefined -fno-sanitize-recover=all \
        -Icore -Itests "tests/$1_test.c" core/*.c -o "build/tests/$1" &&
    "build/tests/$1" && echo "$1 ok"' run
