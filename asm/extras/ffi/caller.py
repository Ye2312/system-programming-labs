import ctypes as C
from pathlib import Path
import sys

U32 = C.c_uint32
WordPointer = C.POINTER(U32)

class LabInput(C.Structure):
    _fields_ = [("tag", U32), ("is_signed", U32), ("n", C.c_size_t),
                ("a", WordPointer), ("b", WordPointer), ("out", WordPointer)]

class LabResult(C.Structure):
    _fields_ = [("status", U32)]

Progress = C.CFUNCTYPE(None, C.c_size_t, C.c_void_p)

def main():
    dll = C.CDLL(str(Path(sys.argv[1]).resolve()))
    solver = dll.lab_asm
    solver.argtypes = [C.POINTER(LabInput), Progress, C.c_void_p]
    solver.restype = LabResult
    assert C.sizeof(LabInput) == 40 and C.sizeof(LabResult) == 4
    assert [getattr(LabInput, f).offset for f, _ in LabInput._fields_] == [0, 4, 8, 16, 24, 32]

    n = 4097
    words = U32 * n
    a, b, out = words(*([0xffffffff] * n)), words(*([1] * n)), words()
    input_data = LabInput(9, 1, n, a, b, out)
    calls = []
    context = C.c_size_t(n)

    @Progress
    def record(done, ctx):
        calls.append((done, C.cast(ctx, C.POINTER(C.c_size_t))[0]))

    r = solver(C.byref(input_data), record, C.byref(context))
    if r.status or list(out) != [1] * n or not calls:
        raise ValueError("signed result or callback")
    boundaries = [0] + [done for done, _ in calls]
    if boundaries[-1] != n or any(not 0 <= y - x <= 4096 for x, y in zip(boundaries, boundaries[1:])):
        raise ValueError("invalid progress")
    if any(size != n for _, size in calls):
        raise ValueError("invalid context")
    input_data.is_signed = 0
    r = solver(C.byref(input_data), Progress(), None)
    if r.status or list(out) != [0xffffffff] * n:
        raise ValueError("unsigned result")
    print(f"ctypes OK; callback boundaries {boundaries[1:]}")

if __name__ == "__main__":
    main()
