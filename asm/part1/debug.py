import os
import random
import subprocess
import traceback

import gdb

binary = gdb.current_progspace().filename
inferior = gdb.selected_inferior()

def command(cmd):
    return gdb.execute(cmd, to_string=True)

def elf_symbols():
    listing = subprocess.check_output(["readelf", "-sW", binary], text=True)
    result = {}
    for line in listing.splitlines():
        fields = line.split()
        if len(fields) == 8 and fields[0].endswith(":") and fields[0][:-1].isdigit():
            result[fields[7]] = (int(fields[1], 16), int(fields[2]))
    return result

syms = elf_symbols()

def write(name, value):
    addr, size = syms[name]
    inferior.write_memory(addr, value.to_bytes(size, "little"))

def read(name):
    addr, size = syms[name]
    return int.from_bytes(inferior.read_memory(addr, size), "little")

def register(name):
    return int(gdb.parse_and_eval("$" + name))

def reference(value):
    digits = format(value, "016b")
    return sum(a != b for a, b in zip(digits, digits[1:]))

def check():
    expected_widths = {"input": 2, "res_base": 1, "res_mod": 1, "ok": 1,
                       "mismatches": 8, "seed": 4}
    for name, width in expected_widths.items():
        if syms[name][1] != width:
            raise ValueError(f"{name}: размер {syms[name][1]}, требуется {width}")
    tests = [0, 65535, 1, 0x8000, 0x7fff, 0xfffe, 0x5555, 0xaaaa, 0x39c6,
             0x000f, 0x0ff0, 0xf00f, 0x3333, 0xcccc]
    for bit in range(16):
        tests.extend([1 << bit, 65535 ^ (1 << bit)])
    rng = random.Random(int(os.environ.get("CHECK_SEED", "9"), 0))
    tests.extend(rng.randrange(65536) for _ in range(24))
    stop = gdb.Breakpoint("*" + hex(syms["done"][0]), internal=True)
    for value in dict.fromkeys(tests):
        command("set $pc = " + hex(syms["_start"][0]))
        write("input", value)
        for name in ("res_base", "res_mod", "ok"):
            write(name, 255)
        command("continue")
        if register("pc") != syms["done"][0]:
            raise AssertionError("Программа остановилась до done")
        got = tuple(read(k) for k in ("res_base", "res_mod", "ok"))
        count = reference(value)
        if got != (count, count, 1) or register("rdi") != 0 or register("rax") != 60:
            raise AssertionError(f"{value:#06x}: получено {got}, ожидалось {(count, count, 1)}")
    stop.delete()
    print(f"make check: прошли {len(set(tests))} различных входов")

def metrics():
    stack = register("rsp")
    input_value = read("input")
    print("symbol             input   bytes   executed")
    for name in ("solve_base", "solve_mod", "ref_gcc", "ref_clang"):
        addr, size = syms[name]
        for value in (input_value, 0xaaaa):
            inferior.write_memory(stack - 8, syms["done"][0].to_bytes(8, "little"))
            command(f"set $rsp = {stack - 8}")
            command(f"set $edi = {value}")
            command(f"set $pc = {addr}")
            executed = 0
            while register("pc") != syms["done"][0]:
                if not addr <= register("pc") < addr + size or executed > 4096:
                    raise AssertionError(f"{name}: управление вышло за границы подпрограммы")
                command("stepi")
                executed += 1
            if register("eax") != reference(value):
                raise AssertionError(f"{name}: неверный ответ для {value:#06x}")
            print(f"{name:16}  {value:#06x}  {size:6}  {executed:9}")

try:
    command("set confirm off")
    command("set pagination off")
    command("set disassembly-flavor intel")
    remote = os.environ.get("GDB_REMOTE")
    if remote:
        command("target remote " + remote)
    else:
        command("starti")
    if os.environ["LAB1_ACTION"] == "check":
        check()
    else:
        metrics()
except Exception:
    traceback.print_exc()
    gdb.execute("quit 1")
