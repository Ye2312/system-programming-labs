#!/bin/sh
set -eu
out=${1:-build/bench}
small=${SMALL_N:-1024}
large=${LARGE_N:-16777216}
mkdir -p "$out"
printf 'compiler,opt,impl,n,min_ns,median_ns,max_ns,checksum\n' > "$out/results.csv"
{
    uname -a
    lscpu
    gcc --version
    clang --version
    printf 'small=%s large=%s; 3 arrays × 4 bytes × n\n' "$small" "$large"
} > "$out/environment.txt"
for cc in gcc clang; do
    for opt in 0 2 3; do
        bin="$out/$cc-O$opt"
        "$cc" -std=c11 -O"$opt" -march=x86-64 -masm=intel -g -Wall -Wextra -Ipart2 experiments/bench.c part2/core.S part2/ref.c part2/inline.c -o "$bin"
        if [ "$opt" = 2 ]; then set -- asm inline ref; else set -- ref; fi
        for impl; do
            for n in "$small" "$large"; do
                measurement=$("$bin" "$n" "$impl")
                printf '%s,O%s,%s\n' "$cc" "$opt" "$measurement" >> "$out/results.csv"
            done
        done
    done
done
cat "$out/results.csv"
