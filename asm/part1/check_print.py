from pathlib import Path
import subprocess
import sys
import tempfile

binary = Path(sys.argv[1]).resolve()
runner = sys.argv[2:]
symbols = subprocess.check_output(["readelf", "-sW", binary], text=True)
input_address = next(int(fields[1], 16) for line in symbols.splitlines()
                     if (fields := line.split()) and fields[-1] == "input")
headers = subprocess.check_output(["readelf", "-lW", binary], text=True)
for line in headers.splitlines():
    fields = line.split()
    if fields[:1] == ["LOAD"]:
        offset, vaddr, _, filesz = [int(field, 16) for field in fields[1:5]]
        if vaddr <= input_address and input_address + 2 <= vaddr + filesz:
            offset += input_address - vaddr
            break
else:
    raise ValueError("input is outside the file-backed segment")

with tempfile.TemporaryDirectory(dir=binary.parent) as directory:
    copy = Path(directory) / "lab1-print"
    image = bytearray(binary.read_bytes())
    for count in range(16):
        value = sum(((count - bit) & 1) << bit for bit in range(count))
        image[offset:offset + 2] = value.to_bytes(2, "little")
        copy.write_bytes(image)
        copy.chmod(0o700)
        output = subprocess.check_output([*runner, str(copy)])
        if output != f"{count}\n".encode():
            raise AssertionError(f"{value:#06x}: {output!r}, expected {count}")
print("Вывод syscall: прошли все 16 возможных ответов")
