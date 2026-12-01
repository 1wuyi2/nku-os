#!/bin/sh
# gdb-multiarch 无 ELF 文件时需先指定远端 RISC-V 架构（grade.sh 的断点启动）。
exec gdb-multiarch -ex 'set architecture riscv:rv64' "$@"
