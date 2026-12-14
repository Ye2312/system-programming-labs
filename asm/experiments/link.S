.intel_syntax noprefix
.text
.globl lab_link_read
.type lab_link_read,@function
lab_link_read:
#ifdef ABSOLUTE
    mov eax, DWORD PTR [lab_link_value]
#else
    mov rax, QWORD PTR [rip + lab_link_value@GOTPCREL]
    mov eax, DWORD PTR [rax]
#endif
    ret
.size lab_link_read,.-lab_link_read

.globl lab_link_call
.type lab_link_call,@function
lab_link_call:
    sub rsp, 8
    call lab_link_read@PLT
    add rsp, 8
    ret
.size lab_link_call,.-lab_link_call
#ifdef HIDDEN_READER
.hidden lab_link_read
#endif

.data
.globl lab_link_value
.type lab_link_value,@object
.size lab_link_value,4
lab_link_value: .long 9
.section .note.GNU-stack,"",@progbits
