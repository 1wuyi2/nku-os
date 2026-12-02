#!/bin/sh
report_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
cd "$report_dir/../code" || exit 1
make gdb < "$report_dir/gdb-shot-$1.gdb"
sleep 5
