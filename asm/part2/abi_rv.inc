.bss
.p2align 3
.Lsaved_sp:
    .space 8
.text
FUNC(abi_invoke)
    addi sp, sp, -224
    sd ra, 216(sp)
    sd gp, 208(sp)
    sd tp, 200(sp)
    csrr t0, fcsr
    sd t0, 192(sp)
    .irp n,0,1,2,3,4,5,6,7,8,9,10,11
        sd s\n, (8*\n)(sp)
        fsd fs\n, (96+8*\n)(sp)
        li s\n, (0x1100+\n)
        fmv.d.x fs\n, s\n
    .endr
    la t0, .Lsaved_sp
    sd sp, 0(t0)
    fsrmi 1
    mv t0, a0
    mv a0, a1
    mv a1, a2
    mv a2, a3
    jalr t0
    la t0, .Lsaved_sp
    ld t0, 0(t0)
    xor t2, t0, sp
    mv sp, t0
    ld t0, 208(sp)
    xor t0, gp, t0
    or t2, t2, t0
    ld t0, 200(sp)
    xor t0, tp, t0
    or t2, t2, t0
    frrm t0
    xori t0, t0, 1
    or t2, t2, t0
    .irp n,0,1,2,3,4,5,6,7,8,9,10,11
        li t0, (0x1100+\n)
        xor t1, s\n, t0
        or t2, t2, t1
        fmv.x.d t1, fs\n
        xor t1, t1, t0
        or t2, t2, t1
        ld s\n, (8*\n)(sp)
        fld fs\n, (96+8*\n)(sp)
    .endr
    ld t0, 192(sp)
    fscsr t0
    ld tp, 200(sp)
    ld gp, 208(sp)
    ld ra, 216(sp)
    addi sp, sp, 224
    snez t2, t2
    slli t2, t2, 32
    slli a0, a0, 32
    srli a0, a0, 32
    or a0, a0, t2
    ret
END(abi_invoke)

FUNC(hostile_callback)
    andi a2, sp, 15
    frrm t0
    xori t0, t0, 1
    or a2, a2, t0

    mv t1, sp
    andi sp, sp, -16
    addi sp, sp, -16
    sd ra, 8(sp)
    sd t1, 0(sp)
    call record_progress
    li t0, -1
    .irp reg,ft0,ft1,ft2,ft3,ft4,ft5,ft6,ft7,ft8,ft9,ft10,ft11,fa0,fa1,fa2,fa3,fa4,fa5,fa6,fa7
        fmv.d.x \reg, t0
    .endr
    .irp reg,a0,a1,a2,a3,a4,a5,a6,a7,t0,t1,t2,t3,t4,t5,t6
        li \reg, -1
    .endr
    ld ra, 8(sp)
    ld sp, 0(sp)
    ret
END(hostile_callback)
