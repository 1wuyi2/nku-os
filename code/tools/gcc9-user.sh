#!/bin/sh
set -eu
: "${LAB5_GCC9_ROOT:?Set LAB5_GCC9_ROOT to the extracted GCC 9 root directory}"
exec "$LAB5_GCC9_ROOT/usr/bin/riscv64-linux-gnu-gcc-9" \
    -B"$LAB5_GCC9_ROOT/usr/lib/gcc-cross/riscv64-linux-gnu/9/" "$@"
