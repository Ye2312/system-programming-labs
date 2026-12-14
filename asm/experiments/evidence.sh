#!/bin/sh
set -eu
out=${1:-build/evidence}
mkdir -p "$out"
exec 3>"$out/commands.log"
run() {
    printf '%s\n' "$*" >&3
    "$@"
}
for compiler in gcc clang; do
    run "$compiler" --version > "$out/$compiler.version"
    for opt in 0 2 3; do
        run "$compiler" -march=x86-64 -std=c11 -O"$opt" -fPIC -c part2/ref.c -o "$out/$compiler-ref-O$opt.o"
        run objdump -dr -Mintel "$out/$compiler-ref-O$opt.o" > "$out/$compiler-ref-O$opt.lst"
    done
    for kind in default wrap; do
        flags=
        if [ "$kind" = wrap ]; then flags=-fwrapv; fi
        run "$compiler" -march=x86-64 -O2 $flags -c experiments/semantic.c -o "$out/$compiler-sem-$kind.o"
        run objdump -dr -Mintel "$out/$compiler-sem-$kind.o" > "$out/$compiler-sem-$kind.lst"
    done
    run "$compiler" -march=x86-64 -O0 -c experiments/semantic.c -o "$out/$compiler-sem-O0.o"
    run objdump -dr -Mintel "$out/$compiler-sem-O0.o" > "$out/$compiler-sem-O0.lst"
    for opt in 0 2; do
        base="$out/$compiler-constraint-O$opt"
        run "$compiler" -march=x86-64 -masm=intel -O"$opt" experiments/constraint.c -o "$base-good"
        run "$compiler" -march=x86-64 -masm=intel -O"$opt" -DBROKEN experiments/constraint.c -o "$base-bad"
        run "$base-good" > "$base.log"
        rc=0
        run "$base-bad" >> "$base.log" || rc=$?
        test "$rc" -eq 1
        run objdump -dr -Mintel "$base-good" > "$base-good.lst"
        run objdump -dr -Mintel "$base-bad" > "$base-bad.lst"
    done
done
run gcc -c -fPIC experiments/link.S -o "$out/link.o"
run gcc -c -fPIC -DABSOLUTE experiments/link.S -o "$out/link-abs.o"
run gcc -c -fPIC -DHIDDEN_READER experiments/link.S -o "$out/link-hidden.o"
run ar rcs "$out/liblablink.a" "$out/link.o"
run gcc -shared "$out/link.o" -o "$out/liblablink.so"
run gcc -shared "$out/link-hidden.o" -o "$out/liblablink-hidden.so"
run gcc -fPIE -pie experiments/link_driver.c "$out/liblablink.a" -o "$out/link-static"
run gcc -fPIE -pie experiments/link_driver.c -L"$out" -llablink '-Wl,-rpath,$ORIGIN' -o "$out/link-dynamic"
run gcc -fPIE -pie experiments/link_driver.c -L"$out" -llablink '-Wl,-rpath,$ORIGIN,-z,now' -o "$out/link-now"
run gcc -fno-pie -no-pie experiments/link_driver.c "$out/link-abs.o" -o "$out/link-abs"
for kind in pie shared; do
    if [ "$kind" = pie ]; then
        set -- -fPIE -pie experiments/link_driver.c
    else
        set -- -shared
    fi
    if run gcc "$@" "$out/link-abs.o" -o "$out/link-abs-$kind" > "$out/abs-$kind.log" 2>&1; then
        printf 'Ошибка эксперимента: абсолютная адресация слинковалась (%s)\n' "$kind" >&2
        exit 1
    fi
done
for mode in static dynamic now abs; do run "$out/link-$mode"; done
for name in link.o link-abs.o link-static link-dynamic link-now liblablink.so liblablink-hidden.so; do
    run readelf -W -s -r -d "$out/$name" > "$out/$name.elf"
    run objdump -dr -Mintel "$out/$name" > "$out/$name.lst"
done
printf 'Листинги и команды записаны в %s\n' "$out"
