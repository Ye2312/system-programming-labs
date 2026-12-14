import argparse
import os
from pathlib import Path
import shlex
import subprocess

HERE = Path(__file__).resolve().parent
PROBE = HERE / "probes.c"
REFERENCE = HERE.parents[1] / "part2" / "ref.c"

class Experiment:
    def __init__(self, output):
        self.out = Path(output).resolve()
        self.out.mkdir(parents=True, exist_ok=True)
        self.log = (self.out / "commands.txt").open("w", encoding="utf-8")
        self.objdump = os.getenv("OBJDUMP", "llvm-objdump")

    def run(self, args, dest=None):
        args = [str(arg) for arg in args]
        command = shlex.join(args)
        print(command, file=self.log, flush=True)
        result = subprocess.run(args, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True)
        if result.returncode:
            raise SystemExit(f"{command}\n{result.stdout}")
        if dest:
            Path(dest).write_text(result.stdout, encoding="utf-8")
        else:
            print(result.stdout, file=self.log)

    def compile(self, family, target, compiler):
        prefix = f"{family}-{target}"
        x86 = target == "x86"
        machine = ["-march=x86-64", "-masm=intel"] if x86 else ["-march=rv64gc", "-mabi=lp64d"]
        tool = [compiler]
        if family == "clang":
            tool += ["--target=x86_64-linux-gnu" if x86 else "--target=riscv64-linux-gnu"]
        base = ["-std=c11", "-ffreestanding", "-fno-stack-protector", "-Wall"]
        variants = [
            ("reference", REFERENCE, ["-O3"]),
            ("probes", PROBE, ["-O2"]),
            ("wrapv", PROBE, ["-O2", "-fwrapv"]),
            ("scalar", PROBE, ["-O3"] + (
                ["-fno-vectorize", "-fno-slp-vectorize"] if family == "clang" else
                ["-fno-tree-vectorize"])),
            ("vector", PROBE, ["-O3"]),
        ]
        variants.append(("experiment-avx2" if x86 else "experiment-rvv", PROBE,
                         ["-O3", "-mavx2"] if x86 else
                         ["-O3", "-march=rv64gcv", "-mrvv-vector-bits=scalable"]))
        for name, source, options in variants:
            stem = self.out / f"{prefix}-{name}"
            obj = stem.with_suffix(".o")
            self.run(tool + base + machine + options + ["-c", source, "-o", obj])
            opts = ["--x86-asm-syntax=intel"] if x86 else []
            self.run([self.objdump, "-dr", "--no-show-raw-insn", *opts, obj],
                     stem.with_suffix(".txt"))
            if name == "probes" and target == "rv":
                self.run([self.objdump, "-s", obj], self.out / f"{prefix}-sections.txt")

def main():
    parser = argparse.ArgumentParser(description='Build real lab_ref and small, named experiments for both ISAs.')
    parser.add_argument("--output", required=True)
    parser.add_argument("--clang-only", action="store_true")
    args = parser.parse_args()
    exp = Experiment(args.output)
    clang = os.getenv("CLANG", "clang")
    lld = os.getenv("LLD", "ld.lld")
    exp.run([clang, "--version"])
    exp.run([lld, "--version"])
    exp.run([exp.objdump, "--version"])
    for target in ("x86", "rv"):
        exp.compile("clang", target, clang)
    if not args.clang_only:
        for target, compiler in (("x86", os.getenv("X86_GCC", "gcc")),
                                 ("rv", os.getenv("RV_GCC", "riscv64-linux-gnu-gcc"))):
            exp.run([compiler, "--version"])
            exp.compile("gcc", target, compiler)

    rv_asm = exp.out / "rv-library.o"
    exp.run([clang, "--target=riscv64-linux-gnu", "-march=rv64gc", "-mabi=lp64d",
             "-c", REFERENCE.with_name("core.S"), "-o", rv_asm])
    exp.run([exp.objdump, "-dr", rv_asm], exp.out / "rv-library.txt")
    obj = exp.out / "relax.o"
    exp.run([clang, "--target=riscv64-linux-gnu", "-march=rv64gc", "-mrelax",
             "-c", HERE / "relax.S", "-o", obj])
    exp.run([exp.objdump, "-dr", obj], exp.out / "relocations.txt")
    for mode in ("relax", "no-relax"):
        elf = exp.out / (mode + ".elf")
        exp.run([lld, "-m", "elf64lriscv", "-static", "-e", "caller", "--" + mode,
                 obj, "-o", elf])
        exp.run([exp.objdump, "-d", elf], exp.out / (mode + ".txt"))
    exp.log.close()
    print(f"Disassembly and compiler commands in {exp.out}")

if __name__ == "__main__":
    main()
