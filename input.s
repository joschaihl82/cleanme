.text
    global main

main:
    pushq %rbp
    movq %rsp, %rbp

    # prepare vectors
    leaq vec1(%rip), %rsi
    leaq vec2(%rip), %rdx
    movups (%rsi), %xmm0
    addps  (%rdx), %xmm0
    movups %xmm0, out(%rip)

    # print message
    leaq msg(%rip), %rdi
    movq $24, %rdx
    movq $1, %rsi
    movq $1, %rax
    syscall

    leave
    ret

    data
.align 16
vec1:
    dword 0x3f800000,0x40000000,0x40400000,0x40800000
vec2:
    dword 0x3f800000,0x3f800000,0x3f800000,0x3f800000
out:
    skip 16
msg:
    ascii "Combined example test\n",0

