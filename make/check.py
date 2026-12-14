import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

task, make, cc = sys.argv[1:]
environment = os.environ.copy()
for key in ("MAKEFLAGS", "MFLAGS", "MAKEOVERRIDES", "PROGRAM", "SRC", "BIN",
            "IMPL", "TYPE", "LOG", "INPUT", "compile_flags"):
    environment.pop(key, None)


def run(*args, data="", valid=True):
    process = subprocess.run(args, input=data, text=True, capture_output=True, env=environment)
    if (process.returncode == 0) != valid:
        raise RuntimeError(f"{args} returned {process.returncode}\n{process.stdout}{process.stderr}")
    return process


def build(*options):
    return run(make, "-j4", f"CC={cc}", *options).stdout


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


def snapshot():
    return {p.name: (p.stat().st_mtime_ns, p.stat().st_size)
            for p in sorted(Path("bin").glob("*.o"))}


def demo():
    build()
    before = snapshot()
    build()
    check(snapshot() == before, "A second make recompiled unchanged sources")
    print("Second make: no objects changed")
    source = Path("src/output.c")
    time.sleep(1.1)
    source.write_text(source.read_text().replace('row("max",', 'row("result",'))
    print('src/output.c: "max" -> "result"')
    print(build(), end="")
    after = snapshot()
    print("object       mtime (ns) before -> after                  bytes before -> after")
    for name in before:
        t1, size1 = before[name]
        t2, size2 = after[name]
        print(f"{name:12} {t1} -> {t2}    {size1} -> {size2}")
    check(before.keys() == after.keys(), "Object list changed")
    check([k for k in before if before[k] != after[k]] == ["output.o"],
          "Expected only output.o to change")
    result = run("bin/max9").stdout
    print(result, end="")
    check(result.endswith("result: -1 -1 -2 2\n"), "Program was not relinked")


def test():
    machine = run(cc, "-dumpmachine").stdout.strip()
    implementations = ["c"]
    if machine.startswith("x86_64") and "linux" in machine:
        implementations.append("asm")
    for name in implementations:
        impl = "IMPL=" + name
        build(impl)
        expected = "a: -3 -2 -2 -4\nb: -1 -1 -5 2\nmax: -1 -1 -2 2\n"
        check(run("bin/max9").stdout == expected, "Random input, seed 9")
        check(run("bin/max9", "0").stdout == "a:\nb:\nmax:\n", "Zero length")
        for value in ("-1", "bad", "18446744073709551615", "18446744073709551616"):
            run("bin/max9", value, valid=False)
        build(impl, "INPUT=file")
        check(run("bin/max9", "example.txt").stdout == expected, "File input")
        run("bin/max9", "missing.txt", valid=False)
        build(impl, "INPUT=stdin")
        answer = run("bin/max9", data="3 -2147483648 -1 4 2147483647 -3 4\n")
        check(answer.stdout.endswith("max: 2147483647 -1 4\n"), "Signed maximum")
        for data in ("", "2 1 4", "1 2147483648 0", "1 2 xyz"):
            run("bin/max9", data=data, valid=False)
        build(impl, "INPUT=stdin", "TYPE=unsigned")
        answer = run("bin/max9", data="2 4294967295 3 1 7\n")
        check(answer.stdout.endswith("max: 4294967295 7\n"), "Unsigned maximum")
        run("bin/max9", data="1 -1 1\n", valid=False)
        build(impl, "LOG=1")
        answer = run("bin/max9", "4097", "27")
        check(answer.stderr.splitlines() == ["processed 4096/4097", "processed 4097/4097"],
              "Progress callback")
        a, b, out = [list(map(int, row.split()[1:])) for row in answer.stdout.splitlines()]
        check(len(a) == len(b) == len(out) == 4097 and out == list(map(max, a, b)),
              "Incorrect maximum across the block boundary")
        print(f"{name}: random, file, stdin, signed, unsigned, errors and progress OK")
    build("clean")
    build()
    before = snapshot()
    time.sleep(1.1)
    Path("src/rng.h").touch()
    build()
    after = snapshot()
    check([k for k in before if before[k] != after[k]] == ["input.o"], "Header dependencies")
    build("compile_flags=-O0 -g")
    changed = snapshot()
    check(all(changed[k] != after[k] for k in after), "Compiler flags")
    build("clean")
    check(not Path("bin").exists(), "Incomplete cleanup")
    Path("src").rename("source")
    options = ["SRC=source", "BIN=out", "PROGRAM=maximum"]
    build(*options)
    check(run("out/maximum").stdout == expected, "Custom paths")
    Path("out/other").write_text("keep")
    build("clean", "BIN=out", "SRC=source", "PROGRAM=other")
    check(Path("out/other").read_text() == "keep", "Unrelated file deleted")
    Path("out/other").unlink()
    build("clean", *options)
    run(make, "PROGRAM=..", "clean", valid=False)
    check(not Path("out").exists(), "Custom cleanup")
    print("Header dependencies, compiler flags, custom paths and clean OK")


with tempfile.TemporaryDirectory() as work:
    shutil.copytree("src", Path(work) / "src")
    for path in ("makefile", "example.txt"):
        shutil.copy(path, work)
    os.chdir(work)
    if task == "demo":
        demo()
    else:
        test()
