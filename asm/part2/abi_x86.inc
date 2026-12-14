.intel_syntax noprefix
.bss
.p2align 3
.Lsaved_sp:
    .space 8
.text
FUNC(abi_invoke)
    push rbx
    push rbp
    push r12
    push r13
    push r14
    push r15
    sub rsp, 24
    mov QWORD PTR [rip + .Lsaved_sp], rsp

    stmxcsr DWORD PTR [rsp]
    fnstcw WORD PTR [rsp + 4]
    mov DWORD PTR [rsp + 8], 0x3f80
    mov WORD PTR [rsp + 12], 0x077f
    ldmxcsr DWORD PTR [rsp + 8]
    fldcw WORD PTR [rsp + 12]
    mov r10, rdi
    mov rdi, rsi
    mov rsi, rdx
    mov rdx, rcx
    mov ebx, 0x1133
    mov ebp, 0x2244
    mov r12d, 0x3355
    mov r13d, 0x4466
    mov r14d, 0x5577
    mov r15d, 0x6688
    call r10
    mov r9d, eax
    xor r8d, r8d
    cmp rsp, QWORD PTR [rip + .Lsaved_sp]
    setne r8b
    mov rsp, QWORD PTR [rip + .Lsaved_sp]
    pushfq
    pop rax
    test eax, 0x400
    cld
    jnz .Lfail
    stmxcsr DWORD PTR [rsp + 16]
    fnstcw WORD PTR [rsp + 20]
    and DWORD PTR [rsp + 16], 0xffc0
    cmp DWORD PTR [rsp + 16], 0x3f80
    jne .Lfail
    cmp WORD PTR [rsp + 20], 0x077f
    jne .Lfail
    cmp rbx, 0x1133
    jne .Lfail
    cmp rbp, 0x2244
    jne .Lfail
    cmp r12, 0x3355
    jne .Lfail
    cmp r13, 0x4466
    jne .Lfail
    cmp r14, 0x5577
    jne .Lfail
    cmp r15, 0x6688
    je .Lrestore
.Lfail:
    mov r8d, 1
.Lrestore:
    ldmxcsr DWORD PTR [rsp]
    fldcw WORD PTR [rsp + 4]
    mov eax, r9d
    shl r8, 32
    or rax, r8
    add rsp, 24
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx
    ret
END(abi_invoke)

FUNC(hostile_callback)

    pushfq
    pop rax
    and eax, 0x400
    cld
    lea rdx, [rsp + 8]
    and edx, 15
    or edx, eax
    push rbp
    mov rbp, rsp
    and rsp, -16
    sub rsp, 16
    stmxcsr DWORD PTR [rsp]
    fnstcw WORD PTR [rsp + 4]
    and DWORD PTR [rsp], 0xffc0
    cmp DWORD PTR [rsp], 0x3f80
    jne .Lcb_bad
    cmp WORD PTR [rsp + 4], 0x077f
    je .Lrecord
.Lcb_bad:
    or edx, 1
.Lrecord:
    call CSYM(record_progress)
    mov rsp, rbp
    pop rbp

    .irp num,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
        pcmpeqd xmm\num, xmm\num
    .endr
    .irp off,16,32,48,64,80,96,112,128
        movdqu XMMWORD PTR [rsp - \off], xmm0
    .endr
    .irp num,0,1,2,3,4,5,6,7
        pcmpeqd mm\num, mm\num
    .endr
    emms
    stmxcsr DWORD PTR [rsp - 4]
    or DWORD PTR [rsp - 4], 0x20
    ldmxcsr DWORD PTR [rsp - 4]
    .irp reg,rax,rcx,rdx,rsi,rdi,r8,r9,r10,r11
        mov \reg, -1
    .endr
    cmp eax, 42
    ret
END(hostile_callback)
