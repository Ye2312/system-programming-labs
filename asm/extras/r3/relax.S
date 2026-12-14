.text
.global caller
.type caller,@function
caller:
    tail callee
.size caller,.-caller
.global callee
.type callee,@function
callee:
    addi a0, a0, 1
    ret
.size callee,.-callee
.section .note.GNU-stack,"",@progbits
