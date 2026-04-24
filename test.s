/* test_input.s
 * Umfangreicher Testfall für table-driven Assembler
 * - AT&T Syntax (Register mit %)
 * - Memory forms per BNF: -imm(%rbp), "ident"(%rbp), "ident"@GOTPCREL(%rip)
 * - Direktiven: .file .text .data .bss .globl .align .byte .quad .zero
 */

/* Datei / Metadaten */
.file 1 "test_input.s"
.text
.globl "main"
.align 16

/* main: prolog */
.L.begin.1:
main:
    push %rbp
    mov %rsp, %rbp
    sub $0x20, %rsp

    /* load immediate 64-bit into rax (movabs) */
    movabs 0x1122334455667788, %rax

    /* store a quad pointing to symbol "global_data" (relocation) */
    /* .quad in data section below */

    /* lea from a named identifier relative to %rbp */
    lea "local_buf"(%rbp), %rsi

    /* mov variants */
    mov %rax, %rbx
    mov %rbx, %rcx
    mov %al, %bl
    mov %eax, %ebx

    /* movzx / movsx */
    movzx %al, %r10
    movsx %eax, %r11

    /* arithmetic */
    add $5, %rax
    sub $1, %rbx
    imul %r10, %r11
    div %rcx
    idiv %rdx

    /* compare and conditional sets */
    cmp $0, %rax
    sete %al
    setne %bl
    setb %cl
    setbe %dl
    setl %sil

    /* logical */
    and %rax, %rbx
    or %rax, %rcx
    xor %rax, %rdx
    not %rax

    /* shifts using %cl */
    shl %cl, %rax
    shr %cl, %rbx
    sar %cl, %rcx

    /* pushes/pops */
    push %r12
    pop %r12

    /* calls: indirect call via register */
    call *%rax

    /* jumps (labels) */
    jmp .L.skip
.L.case.1:
    je .L.equal
    jne .L.notequal
    jl .L.less
    jle .L.leq

.L.equal:
    mov $1, %rax
    jmp .L.after_cmp

.L.notequal:
    mov $2, %rax
    jmp .L.after_cmp

.L.less:
    mov $3, %rax

.L.leq:
    mov $4, %rax

.L.after_cmp:
    /* set flags test */
    test %rax, %rax

.L.skip:
    /* SSE / XMM instructions */
    movss %xmm0, %xmm1
    movsd %xmm2, %xmm3
    addss %xmm1, %xmm2
    subss %xmm2, %xmm3
    mulss %xmm3, %xmm4
    divss %xmm4, %xmm5

    addsd %xmm1, %xmm2
    subsd %xmm2, %xmm3
    mulsd %xmm3, %xmm4
    divsd %xmm4, %xmm5

    cvtsi2sd %rax, %xmm0
    cvtss2sd %xmm1, %xmm2
    cvtsd2ss %xmm2, %xmm3
    cvttss2si %xmm1, %r13
    cvttsd2si %xmm2, %r14

    ucomiss %xmm0, %xmm1
    ucomisd %xmm2, %xmm3

    xorps %xmm0, %xmm1
    xorpd %xmm2, %xmm3

    movd %eax, %xmm0
    movq %rax, %xmm1

    /* movz / movs (size specifier + memory operand) */
    movz b -1(%rbp), %r8
    movs w "shortarr"(%rbp), %r9

    /* movabs with label (relocation) */
    movabs "global_data", %r15

    /* memory operand forms: offset(base), "ident"(base), ident@GOTPCREL(base) */
    mov -8(%rbp), %rax
    mov "global_data"(%rbp), %rbx
    mov "global_data"@GOTPCREL(%rip), %rcx

    /* movss/movsd from memory to xmm */
    movss "float_val"(%rbp), %xmm0
    movsd "double_val"(%rbp), %xmm1

    /* movd/movq from reg to xmm already shown above */

    /* system calls and returns */
    mov $60, %rax    /* syscall: exit */
    mov $0, %rdi
    syscall

    /* epilog (unreachable due to syscall) */
    leave
    ret

/* Data section */
.data
.align 8
.globl "global_data"
"global_data":
    .quad "main" -4        /* relocation to main with addend -4 */
    .byte 0x7f
    .zero 7

"float_val":
    .byte 0x00  /* placeholder bytes for movss test */

"double_val":
    .quad 0x3FF0000000000000  /* 1.0 as double */

"shortarr":
    .byte 0x01 0x02

"local_buf":
    .zero 32

/* BSS section */
.bss
.align 8
"bss_area":
    .zero 64

/* Additional labels to exercise label forms */
.L.case.2:
    nop
.L.end.1:
    nop

