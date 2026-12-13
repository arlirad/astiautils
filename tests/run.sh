#!/bin/sh
# Host tests for libastiautils: the same sources built against the host libc.
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
out=${ASTIAUTILS_TEST_BUILD:-$root/build/host}
clang=${CLANG:-clang}

rm -rf "$out"
mkdir -p "$out"

$clang -std=c11 -Wall -Wextra -Werror -Wno-unused-function -D_DEFAULT_SOURCE \
    -I "$root/include" "$root"/src/*.c "$root/tests/utils_test.c" \
    -o "$out/utils_test"

$clang -std=c11 -Wall -Wextra -Werror -Wno-unused-function -D_DEFAULT_SOURCE \
    -I "$root/include" "$root"/src/*.c "$root/tests/yaml_test.c" \
    -o "$out/yaml_test"

"$out/yaml_test"

"$out/utils_test"
