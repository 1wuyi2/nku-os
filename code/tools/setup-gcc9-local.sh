#!/bin/sh
set -eu

project_dir=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
toolchain_dir="$project_dir/.toolchains/gcc9"
mkdir -p "$toolchain_dir"
cd "$toolchain_dir"
apt download gcc-9-riscv64-linux-gnu cpp-9-riscv64-linux-gnu gcc-9-riscv64-linux-gnu-base
dpkg-deb -x cpp-9-riscv64-linux-gnu_*.deb root
dpkg-deb -x gcc-9-riscv64-linux-gnu-base_*.deb root
dpkg-deb -x gcc-9-riscv64-linux-gnu_*.deb root
ln -sfn /usr/bin/riscv64-unknown-elf-as root/usr/lib/gcc-cross/riscv64-linux-gnu/9/as
printf 'LAB5_GCC9_ROOT=%s/root\n' "$toolchain_dir"
