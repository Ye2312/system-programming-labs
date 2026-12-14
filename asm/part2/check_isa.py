import argparse
import re
import sys
from pathlib import Path

banned = {
    "popcnt", "lzcnt", "tzcnt", "andn", "bextr", "blsi", "blsmsk", "blsr",
    "bzhi", "mulx", "pdep", "pext", "rorx", "sarx", "shlx", "shrx",
}

instruction = re.compile(r"^\s*[0-9a-f]+:\s+(?:[0-9a-f]{2}\s+)+([a-z][a-z0-9]+)\b")
parser = argparse.ArgumentParser(description='Reject the instructions prohibited in the baseline assembly object files.')
parser.add_argument("listing", type=Path)
parser.add_argument("--no-simd", action="store_true")
args = parser.parse_args()
simd_register = re.compile(r"\b(?:mm|xmm|ymm|zmm)\d+\b")
simd_ops = {"emms", "ldmxcsr", "stmxcsr", "sfence", "lfence", "mfence", "maskmovq"}
count = 0
for line in args.listing.read_text().splitlines():
    match = instruction.match(line)
    if match:
        count += 1
        op = match.group(1)
        uses_simd = op in simd_ops or simd_register.search(line)
        if op in banned or op.startswith("v") or (args.no_simd and uses_simd):
            sys.exit("prohibited instruction: " + line.strip())
if not count:
    sys.exit("no decoded instructions found")
print(f"PASS checked {count} assembly instructions")
