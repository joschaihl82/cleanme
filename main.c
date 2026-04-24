/* main.c
 *
 * Minimal x86-64 emulator skeleton and instruction decoder in C.
 * - CPU state: RAX..R15, RIP, RFLAGS, XMM0..XMM15
 * - Memory: flat allocation
 * - Decoder: prefixes, REX, 0x0F multi-opcodes, ModR/M, SIB, imm/displacements
 * - Execution: a small integer subset (mov r64, imm64; add/sub/xor; mov reg<->reg/mem; push/pop; call/ret; jmp)
 * - SSE/SSE2: decoded and printed, execution stubs provided (fill in vector ops)
 *
 * Build:
 *   make
 *
 * Author: scaffold for user to extend
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <inttypes.h>
#include <assert.h>

/* Optional GUI/audio libs (linked in Makefile). We don't use them in console mode yet. */
#include <SDL2/SDL.h>
#include <alsa/asoundlib.h>

/* Basic config */
#define MEM_SIZE (1<<20) /* 1 MiB flat memory for testing */
#define STACK_BASE (MEM_SIZE - 0x1000)

typedef struct {
    uint64_t r[16]; /* RAX..R15 */
    uint64_t rip;
    uint64_t rflags;
    uint8_t xmm[16][16]; /* 16 XMM registers of 128 bits (16 bytes) */
} cpu_t;

uint8_t *memory;
cpu_t cpu;

/* helpers */
static inline uint64_t read_u64(const uint8_t *p) {
    uint64_t v = 0;
    for (int i=7;i>=0;--i) v = (v<<8) | p[i];
    return v;
}

/* Memory access (simple, no protection) */
uint8_t mem_read8(uint64_t addr) {
    if (addr >= MEM_SIZE) { fprintf(stderr,"mem read OOB @0x%016" PRIx64 "\n", addr); exit(1); }
    return memory[addr];
}
void mem_write8(uint64_t addr, uint8_t v) {
    if (addr >= MEM_SIZE) { fprintf(stderr,"mem write OOB @0x%016" PRIx64 "\n", addr); exit(1); }
    memory[addr] = v;
}
uint64_t mem_read64(uint64_t addr) {
    if (addr+7 >= MEM_SIZE) { fprintf(stderr,"mem read64 OOB @0x%016" PRIx64 "\n", addr); exit(1); }
    uint64_t v = 0;
    for (int i=0;i<8;i++) v |= ((uint64_t)memory[addr+i]) << (8*i);
    return v;
}
void mem_write64(uint64_t addr, uint64_t v) {
    if (addr+7 >= MEM_SIZE) { fprintf(stderr,"mem write64 OOB @0x%016" PRIx64 "\n", addr); exit(1); }
    for (int i=0;i<8;i++) memory[addr+i] = (v >> (8*i)) & 0xFF;
}

/* decode helpers */
typedef struct {
    const uint8_t *code;
    size_t code_len;
    size_t ip; /* offset into code buffer (not cpu.rip) */
    uint8_t prefixes[16];
    int n_prefixes;
    uint8_t rex; /* 0 if none, else rex byte */
    int operand_size_16; /* 66 prefix toggles some things - we keep basic flags */
    int address_size_32; /* 0 = 64-bit default, 1 if 0x67 used (not fully implemented) */
} decoder_t;

void dec_init(decoder_t *d, const uint8_t *code, size_t len) {
    d->code = code; d->code_len = len; d->ip = 0;
    d->n_prefixes = 0; d->rex = 0; d->operand_size_16 = 0; d->address_size_32 = 0;
}

int dec_eof(decoder_t *d) { return d->ip >= d->code_len; }
uint8_t dec_peek(decoder_t *d) { return d->code[d->ip]; }
uint8_t dec_fetch(decoder_t *d) { return d->code[d->ip++]; }

/* record textual trace */
void trace_printf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
}

/* decode prefix group */
void decode_prefixes(decoder_t *d) {
    d->n_prefixes = 0; d->rex = 0; d->operand_size_16 = 0; d->address_size_32 = 0;
    int again = 1;
    while (again && d->ip < d->code_len) {
        uint8_t b = dec_peek(d);
        switch (b) {
            /* legacy prefixes */
            case 0xF0: case 0xF2: case 0xF3: /* lock / repne / rep */
            case 0x2E: case 0x36: case 0x3E: case 0x26: case 0x64: case 0x65: /* segment */
            case 0x66: /* operand-size override (toggle 16/32) */
            case 0x67: /* address-size override */
                d->prefixes[d->n_prefixes++] = dec_fetch(d);
                if (b == 0x66) d->operand_size_16 = 1;
                if (b == 0x67) d->address_size_32 = 1;
                break;
            default:
                /* REX in 64-bit mode: 0x40-0x4F */
                if ((b & 0xF0) == 0x40) {
                    d->rex = dec_fetch(d);
                } else {
                    again = 0;
                }
                break;
        }
    }
}

/* decode ModR/M & SIB; returns decoded addressing components in out params */
typedef struct {
    int mod, reg, rm;
    int has_sib;
    int sib_scale, sib_index, sib_base;
    int disp_bytes;
    int64_t disp;
} modrm_t;

void decode_modrm(decoder_t *d, modrm_t *m) {
    uint8_t v = dec_fetch(d);
    m->mod = (v >> 6) & 3;
    m->reg = (v >> 3) & 7;
    m->rm  = v & 7;
    m->has_sib = 0;
    m->sib_scale = m->sib_index = m->sib_base = 0;
    m->disp_bytes = 0; m->disp = 0;
    if (m->rm == 4 && !d->address_size_32) { /* SIB present */
        m->has_sib = 1;
        uint8_t s = dec_fetch(d);
        m->sib_scale = (s >> 6) & 3;
        m->sib_index = (s >> 3) & 7;
        m->sib_base  = s & 7;
    }
    if ((m->mod == 0 && m->rm == 5 && !d->address_size_32) || (m->mod == 0 && m->rm == 5 && d->address_size_32)) {
        /* disp32 */
        m->disp_bytes = 4;
        uint32_t lo = dec_fetch(d) | (dec_fetch(d)<<8) | (dec_fetch(d)<<16) | (dec_fetch(d)<<24);
        m->disp = (int64_t)(int32_t)lo;
    } else if (m->mod == 1) {
        m->disp_bytes = 1;
        int8_t dd = (int8_t)dec_fetch(d);
        m->disp = dd;
    } else if (m->mod == 2) {
        m->disp_bytes = 4;
        uint32_t lo = dec_fetch(d) | (dec_fetch(d)<<8) | (dec_fetch(d)<<16) | (dec_fetch(d)<<24);
        m->disp = (int64_t)(int32_t)lo;
    }
}

/* get register name helpers */
const char *gpr64name(int r) {
    static const char *names[16] = {
        "rax","rcx","rdx","rbx","rsp","rbp","rsi","rdi",
        "r8","r9","r10","r11","r12","r13","r14","r15"
    };
    if (r < 0 || r >= 16) return "?";
    return names[r];
}

/* Evaluate ModR/M to an effective 64-bit address (simple, ignores some complex encodings) */
uint64_t eval_modrm_addr(decoder_t *d, modrm_t *m) {
    (void)d;
    /* For simplicity: assume 64-bit mode, no special SIB indexing except base register usage. */
    uint64_t base = 0;
    if (m->has_sib) {
        /* base is sib_base, index unused for now */
        base = cpu.r[m->sib_base];
    } else {
        base = cpu.r[m->rm];
    }
    int64_t disp = m->disp;
    uint64_t addr = base + disp;
    return addr;
}

/* Execution of a decoded instruction: many opcodes left as TODO */
int execute_instruction(decoder_t *d) {
    size_t start_ip = d->ip;
    decode_prefixes(d);
    uint8_t op = dec_fetch(d);
    /* handle 0x0F two-byte opcodes */
    if (op == 0x0F) {
        uint8_t op2 = dec_fetch(d);
        /* Many SSE/SSE2 opcodes live here. We'll decode and print for now, and provide a stub to implement semantics. */
        /* Example: 0F 28 = MOVAPS / MOVAPD depending on 0x66 prefix */
        if (op2 == 0x28) {
            /* MOVAPS/MOVAPD - move aligned packed */
            if (!dec_eof(d)) {
                modrm_t m; decode_modrm(d, &m);
                trace_printf("[DECODE] SSE MOVAP? op=0F 28 mod=%d reg=%d rm=%d (implement semantics)\n", m.mod, m.reg, m.rm);
                /* TODO: implement XMM move semantics */
            }
            return 1;
        } else {
            trace_printf("[DECODE] 0F opcode 0x%02X - SSE/extended; decoded (no exec)\n", op2);
            /* skip common ModR/M if present (rough heuristic) */
            if ((op2 >= 0x10 && op2 <= 0x1F) || (op2 >= 0x50 && op2 <= 0x5F) || (op2>=0x70 && op2<=0x7F)) {
                modrm_t m; decode_modrm(d,&m);
            }
            return 1;
        }
    }

    /* Single-byte opcodes implemented (small useful subset) */
    if (op >= 0xB8 && op <= 0xBF) {
        /* MOV r64, imm64 */
        int reg = op - 0xB8;
        uint64_t imm = 0;
        for (int i=0;i<8;i++) imm |= ((uint64_t)dec_fetch(d)) << (8*i);
        cpu.r[reg] = imm;
        trace_printf("0x%04zx: MOV %s, 0x%016" PRIx64 "\n", start_ip, gpr64name(reg), imm);
        return 1;
    }

    switch (op) {
        case 0x90: /* NOP */
            trace_printf("0x%04zx: NOP\n", start_ip);
            return 1;
        case 0xC3: /* RET */
            /* pop return address from stack */
            {
                uint64_t ret = mem_read64(cpu.r[4]); /* rsp */
                cpu.r[4] += 8;
                cpu.rip = ret;
                trace_printf("0x%04zx: RET -> rip=0x%016" PRIx64 "\n", start_ip, cpu.rip);
                return 0; /* special: we set RIP externally, signal to caller */
            }
        case 0xE9: /* JMP rel32 */
            {
                uint32_t disp = dec_fetch(d) | (dec_fetch(d)<<8) | (dec_fetch(d)<<16) | (dec_fetch(d)<<24);
                int64_t simmd = (int32_t)disp;
                cpu.rip = cpu.rip + (d->ip - start_ip) + simmd;
                trace_printf("0x%04zx: JMP rel32 -> new rip=0x%016" PRIx64 "\n", start_ip, cpu.rip);
                return 0;
            }
        case 0xEB: /* JMP rel8 */
            {
                int8_t d8 = (int8_t)dec_fetch(d);
                cpu.rip = cpu.rip + (d->ip - start_ip) + d8;
                trace_printf("0x%04zx: JMP rel8 -> new rip=0x%016" PRIx64 "\n", start_ip, cpu.rip);
                return 0;
            }
        case 0xE8: /* CALL rel32 */
            {
                uint32_t disp = dec_fetch(d) | (dec_fetch(d)<<8) | (dec_fetch(d)<<16) | (dec_fetch(d)<<24);
                int64_t simmd = (int32_t)disp;
                uint64_t next = cpu.rip + (d->ip - start_ip);
                cpu.r[4] -= 8; mem_write64(cpu.r[4], next); /* push RSP-8 */
                cpu.rip = next + simmd;
                trace_printf("0x%04zx: CALL rel32 -> new rip=0x%016" PRIx64 " pushed 0x%016" PRIx64 "\n", start_ip, cpu.rip, next);
                return 0;
            }
        case 0x50: case 0x51: case 0x52: case 0x53: case 0x54: case 0x55: case 0x56: case 0x57: {
            int reg = op - 0x50;
            cpu.r[4] -= 8; mem_write64(cpu.r[4], cpu.r[reg]); /* push reg */
            trace_printf("0x%04zx: PUSH %s -> [rsp]=0x%016" PRIx64 "\n", start_ip, gpr64name(reg), cpu.r[reg]);
            return 1;
        }
        case 0x58: case 0x59: case 0x5A: case 0x5B: case 0x5C: case 0x5D: case 0x5E: case 0x5F: {
            int reg = op - 0x58;
            cpu.r[reg] = mem_read64(cpu.r[4]); cpu.r[4] += 8;
            trace_printf("0x%04zx: POP %s -> 0x%016" PRIx64 "\n", start_ip, gpr64name(reg), cpu.r[reg]);
            return 1;
        }
        case 0x01: { /* ADD r/m64, r64  (uses ModR/M) */
            modrm_t m; decode_modrm(d,&m);
            int reg = m.reg; /* source */
            if (m.mod == 3) {
                int rm = m.rm;
                cpu.r[rm] = cpu.r[rm] + cpu.r[reg];
                trace_printf("0x%04zx: ADD %s, %s -> 0x%016" PRIx64 "\n", start_ip, gpr64name(m.rm), gpr64name(m.reg), cpu.r[rm]);
            } else {
                uint64_t addr = eval_modrm_addr(d,&m);
                uint64_t val = mem_read64(addr);
                uint64_t res = val + cpu.r[reg];
                mem_write64(addr, res);
                trace_printf("0x%04zx: ADD [0x%016" PRIx64 "], %s -> 0x%016" PRIx64 "\n", start_ip, addr, gpr64name(m.reg), res);
            }
            return 1;
        }
        case 0x29: { /* SUB r/m64, r64 ??? -- actually 29 = SUB r/m32, r32; but we'll treat as 64 for scaffold */
            modrm_t m; decode_modrm(d,&m);
            int reg = m.reg;
            if (m.mod == 3) {
                int rm = m.rm;
                cpu.r[rm] = cpu.r[rm] - cpu.r[reg];
                trace_printf("0x%04zx: SUB %s, %s -> 0x%016" PRIx64 "\n", start_ip, gpr64name(m.rm), gpr64name(m.reg), cpu.r[rm]);
            } else {
                uint64_t addr = eval_modrm_addr(d,&m);
                uint64_t val = mem_read64(addr);
                uint64_t res = val - cpu.r[reg];
                mem_write64(addr, res);
                trace_printf("0x%04zx: SUB [0x%016" PRIx64 "], %s -> 0x%016" PRIx64 "\n", start_ip, addr, gpr64name(m.reg), res);
            }
            return 1;
        }
        case 0x89: { /* MOV r/m64, r64 */
            modrm_t m; decode_modrm(d,&m);
            int reg = m.reg;
            if (m.mod == 3) {
                cpu.r[m.rm] = cpu.r[reg];
                trace_printf("0x%04zx: MOV %s, %s\n", start_ip, gpr64name(m.rm), gpr64name(m.reg));
            } else {
                uint64_t addr = eval_modrm_addr(d,&m);
                mem_write64(addr, cpu.r[reg]);
                trace_printf("0x%04zx: MOV [0x%016" PRIx64 "], %s\n", start_ip, addr, gpr64name(m.reg));
            }
            return 1;
        }
        case 0x8B: { /* MOV r64, r/m64 */
            modrm_t m; decode_modrm(d,&m);
            if (m.mod == 3) {
                cpu.r[m.reg] = cpu.r[m.rm];
                trace_printf("0x%04zx: MOV %s, %s\n", start_ip, gpr64name(m.reg), gpr64name(m.rm));
            } else {
                uint64_t addr = eval_modrm_addr(d,&m);
                uint64_t val = mem_read64(addr);
                cpu.r[m.reg] = val;
                trace_printf("0x%04zx: MOV %s, [0x%016" PRIx64 "] -> 0x%016" PRIx64 "\n", start_ip, gpr64name(m.reg), addr, val);
            }
            return 1;
        }
        default:
            trace_printf("0x%04zx: UNIMPLEMENTED OPCODE 0x%02X (stopping)\n", start_ip, op);
            return 0;
    }
}

/* Simple run loop: uses a code buffer (not full memory). For a real emulator you'd fetch from memory at RIP. */
void run_blob(const uint8_t *blob, size_t len) {
    decoder_t d;
    dec_init(&d, blob, len);

    /* Initialize CPU state sample */
    memset(&cpu, 0, sizeof(cpu));
    cpu.r[4] = STACK_BASE; /* rsp */
    cpu.rip = 0;

    trace_printf("=== START EMU ===\n");
    while (d.ip < d.code_len) {
        cpu.rip = d.ip; /* keep them aligned for tracing */
        size_t before = d.ip;
        int cont = execute_instruction(&d);
        if (!cont) {
            /* Either we changed cpu.rip (jmp/call/ret) or an unimplemented opcode stopped us.
             * For this scaffold we update decoder position from cpu.rip (if within blob) or break.
             */
            if (cpu.rip < d.code_len) {
                d.ip = (size_t)cpu.rip;
                continue;
            } else {
                trace_printf("=> control transfer to outside blob (0x%016" PRIx64 "), stopping\n", cpu.rip);
                break;
            }
        }
        if (d.ip == before) d.ip++; /* avoid infinite loop if instruction consumed nothing */
    }
    trace_printf("=== END EMU ===\n");
}

/* small test blob: mov rax, imm ; mov rbx, imm ; add rax, rbx ; push rax ; pop rcx ; ret */
uint8_t rom[] = {
    /* mov rax, 0x1122334455667788 */
    0x48, 0xB8, 0x88,0x77,0x66,0x55,0x44,0x33,0x22,0x11,
    /* mov rbx, 0x10 */
    0x48, 0xBB, 0x10,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    /* add rax, rbx  -> opcode: 01 D8 (01 /r) where /r encodes modrm: mod=3 reg=rbx(3) rm=rax(0) => 0xD8 */
    0x01, 0xD8,
    /* push rax */
    0x50,
    /* pop rcx */
    0x59,
    /* ret */
    0xC3
};

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    memory = calloc(1, MEM_SIZE);
    if (!memory) { perror("calloc"); return 1; }

    /* Basic note about SDL/ALSA usage: currently not used; left here for linking so you can add GUI/audio later */
    if (SDL_Init(0) != 0) {
        /* Not fatal: SDL may not be present on minimal systems; we continue in console mode */
        // fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
    } else {
        SDL_Quit(); /* not using GUI yet */
    }

    /* Run sample blob */
    run_blob(rom, sizeof(rom));
    free(memory);
    return 0;
}

