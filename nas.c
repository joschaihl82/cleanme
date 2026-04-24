/* copyright (c) 2018 charles e. youse (charles@gnuless.org).
   all rights reserved.

 redistribution and use in source and binary forms, with or without
 modification, are permitted provided that the following conditions are met:

 * Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

 * Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

 this software is provided by the copyright holders and contributors "as is"
 and any express or implied warranties, including, but not limited to, the
 implied warranties of merchantability and fitness for a particular purpose are
 disclaimed. in no event shall the copyright holder or contributors be liable
 for any direct, indirect, incidental, special, exemplary, or consequential
 damages (including, but not limited to, procurement of substitute goods or
 services; loss of use, data, or profits; or business interruption) however
 caused and on any theory of liability, whether in contract, strict liability,
 or tort (including negligence or otherwise) arising in any way out of the use
 of this software, even if advised of the possibility of such damage. */

#include <stdio.h>
#include <stddef.h>
#include <limits.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

/* definitions for relocatable object modules (.o files) */

#define obj_magic   0x252a2131

struct obj_header
{
    int      magic;
    unsigned text_bytes;
    unsigned data_bytes;
    unsigned nr_symbols;
    unsigned nr_relocs;
    unsigned name_bytes;
    unsigned reserved;
};

#define obj_text_offset(hdr)        (sizeof(hdr))
#define obj_data_offset(hdr)        (obj_text_offset(hdr) + obj_roundup((hdr).text_bytes))
#define obj_symbols_offset(hdr)     (obj_data_offset(hdr) + obj_roundup((hdr).data_bytes))
#define obj_symbol_offset(hdr,n)    (obj_symbols_offset(hdr) + ((n) * sizeof(struct obj_symbol)))
#define obj_relocs_offset(hdr)      (obj_symbols_offset(hdr) + obj_roundup((hdr).nr_symbols * sizeof(struct obj_symbol)))
#define obj_reloc_offset(hdr,n)     (obj_relocs_offset(hdr) + ((n) * sizeof(struct obj_reloc)))
#define obj_names_offset(hdr)       (obj_relocs_offset(hdr) + obj_roundup((hdr).nr_relocs * sizeof(struct obj_reloc)))
#define obj_align               8
#define obj_roundup(offset)     (((offset) % obj_align) ? ((offset) + (obj_align - ((offset) % obj_align)))  : (offset))


/* symbol flags and macros */

#define obj_symbol_seg_abs      0x00000000      /* .. absolute .. */
#define obj_symbol_seg_text     0x00000001      /* .. text .. */
#define obj_symbol_seg_data     0x00000002      /* .. data .. */
#define obj_symbol_seg_bss      0x00000003      /* .. bss .. */
#define obj_symbol_seg_unknown  0x00000004      /* .. used but undefined .. */
#define obj_symbol_global       0x00000008      /* .. global linkage .. */
#define obj_symbol_defined      0x00000010      /* .. defined .. */
#define obj_symbol_align        0x0000ff00      /* .. bss alignment .. */

#define obj_symbol_valid_align(al)      ((al) <= 8)

#define obj_symbol_get_seg(sym)         ((sym).flags & 0x07)
#define obj_symbol_set_seg(sym,seg)     ((sym).flags = ((sym).flags & ~(0x07)) | ((seg) & 0x07))
#define obj_symbol_get_align(sym)       (((sym).flags & obj_symbol_align) >> 8)
#define obj_symbol_set_align(sym,al)    ((sym).flags = ((sym).flags & ~(obj_symbol_align)) | (((al) << 8) & obj_symbol_align))

struct obj_symbol
{
    int      flags;
    unsigned index;             /* into name section of symbol name */
    unsigned value;             /* address in segment (or size if bss) */
    unsigned reserved;
};

/* relocation flags and macros */

#define obj_reloc_type_none     0x00000000      /* .. none (relocated to absolute) .. */
#define obj_reloc_type_rel      0x00000004      /* .. relative to rIP .. */
#define obj_reloc_type_pc32     0x00000008      /* .. relative, 32-bit (for near jumps) .. */

#define obj_reloc_size_8        0x00000000      /* .. 8-bit .. */
#define obj_reloc_size_16       0x00000001      /* .. 16 .. */
#define obj_reloc_size_32       0x00000002      /* .. 32 .. */
#define obj_reloc_size_64       0x00000003      /* .. 64 */

#define obj_reloc_get_size(rel)         ((rel).flags & 0x03)
#define obj_reloc_set_size(rel,sz)      ((rel).flags = ((rel).flags & ~(0x03)) | ((sz) & 0x03))

struct obj_reloc
{
    int      flags;
    unsigned index;             /* into symbol section of referenced symbol */
    unsigned target;            /* offset to fixup in target segment */
    unsigned reserved;
};

/* don't allow text or data segments larger than 256mb. more than
   7 hex digits will require a change to the listing format. */

#define max_bytes           ((256 * 1024 * 1024) - 1)

/* an impossible address to tell us there isn't one */

#define no_address          -1

/* numbers marking the first and final passes. the distance between 
   them limits the total number of passes that can be made, but any
   more than a few passes indicates a serious problem, anyway. */

#define first_pass          1
#define final_pass          100

/* max number of opcode bytes encoded in the instruction table */

#define max_insn_opcodes    3

/* fully-qualified instructions are of variable length, between 1 and 15 bytes. */

#define max_insn_length     15

/* maximum number of characters per input line. this is arbitrary, 
   but a fixed length simplifies the scanner considerably. */

#define max_input_line      1024

/* no instructions with more than 3 operands (yet?) */

#define max_operands        3

/* tokens from scan(). tokens 1..127 represent their ascii counterparts.
   registers also double as tokens, so their values must be distinct. */

#define none                0

#define name                128     /* classes */
#define pseudo              129
#define number              130
                                    
#define byte                140     /* keywords */
#define word                141
#define dword               142
#define qword               143

    /* each register value serves not only as a distinct token,
       but also as a store of data about that register. */

#define reg                 0x80000000      /* any register */
#define reg_low             0x40000000      /* new byte registers sil, dil etc. */
#define reg_high            0x20000000      /* legacy high-byte registers ah, ch etc. */

#define reg_gp              0x0f000000      /* any gp register */
#define reg_8               0x08000000
#define reg_16              0x04000000
#define reg_32              0x02000000
#define reg_64              0x01000000
#define reg_size            0x0f000000      /* gp register size */

#define reg_encoding        0x00f00000      /* 4 bits for register encoding */
#define reg_encode(x)       (((x) << 20) & reg_encoding)
#define reg_decode(x)       (((x) & reg_encoding) >> 20)

#define reg_seg2            0x00080000      /* ss, cs, ds, es */
#define reg_seg3            0x00040000      /* fs or gs */
#define reg_crl             0x00020000      /* cr0-cr7 */
#define reg_crh             0x00010000      /* cr8-cr15 */
#define reg_x               0x00008000      /* xmm0-15 */

#define reg_seg             (reg_seg2 | reg_seg3)

#define reg_rip             (reg | 150)     /* registers */

#define reg_al              (reg | reg_8 | reg_encode(0) | 151)
#define reg_ah              (reg | reg_8 | reg_high | reg_encode(4) | 152)
#define reg_ax              (reg | reg_16 | reg_encode(0) | 153)
#define reg_eax             (reg | reg_32 | reg_encode(0) | 154)
#define reg_rax             (reg | reg_64 | reg_encode(0) | 155)

#define reg_bl              (reg | reg_8 | reg_encode(3) | 156)
#define reg_bh              (reg | reg_8 | reg_high | reg_encode(7) | 157)
#define reg_bx              (reg | reg_16 | reg_encode(3) | 158)
#define reg_ebx             (reg | reg_32 | reg_encode(3) | 159)
#define reg_rbx             (reg | reg_64 | reg_encode(3) | 160)

#define reg_cl              (reg | reg_8 | reg_encode(1) | 161)
#define reg_ch              (reg | reg_8 | reg_high | reg_encode(5) | 162)
#define reg_cx              (reg | reg_16 | reg_encode(1) | 163)
#define reg_ecx             (reg | reg_32 | reg_encode(1) | 164)
#define reg_rcx             (reg | reg_64 | reg_encode(1) | 165)

#define reg_dl              (reg | reg_8 | reg_encode(2) | 166)
#define reg_dh              (reg | reg_8 | reg_high | reg_encode(6) | 167)
#define reg_dx              (reg | reg_16 | reg_encode(2) | 168)
#define reg_edx             (reg | reg_32 | reg_encode(2) | 169)
#define reg_rdx             (reg | reg_64 | reg_encode(2) | 170)

#define reg_bpl             (reg | reg_8 | reg_low | reg_encode(5) | 171)
#define reg_bp              (reg | reg_16 | reg_encode(5) | 172)
#define reg_ebp             (reg | reg_32 | reg_encode(5) | 173)
#define reg_rbp             (reg | reg_64 | reg_encode(5) | 174)

#define reg_spl             (reg | reg_8 | reg_low | reg_encode(4) | 175)
#define reg_sp              (reg | reg_16 | reg_encode(4) | 176)
#define reg_esp             (reg | reg_32 | reg_encode(4) | 177)
#define reg_rsp             (reg | reg_64 | reg_encode(4) | 178)

#define reg_sil             (reg | reg_8 | reg_low | reg_encode(6) | 179)
#define reg_si              (reg | reg_16 | reg_encode(6) | 180)
#define reg_esi             (reg | reg_32 | reg_encode(6) | 181)
#define reg_rsi             (reg | reg_64 | reg_encode(6) | 182)

#define reg_dil             (reg | reg_8 | reg_low | reg_encode(7) | 183)
#define reg_di              (reg | reg_16 | reg_encode(7) | 184)
#define reg_edi             (reg | reg_32 | reg_encode(7) | 185)
#define reg_rdi             (reg | reg_64 | reg_encode(7) | 186)

#define reg_r8b             (reg | reg_8 | reg_encode(8) | 187)
#define reg_r8w             (reg | reg_16 | reg_encode(8) | 188)
#define reg_r8d             (reg | reg_32 | reg_encode(8) | 189)
#define reg_r8              (reg | reg_64 | reg_encode(8) | 190)

#define reg_r9b             (reg | reg_8 | reg_encode(9) | 207)
#define reg_r9w             (reg | reg_16 | reg_encode(9) | 208)
#define reg_r9d             (reg | reg_32 | reg_encode(9) | 209)
#define reg_r9              (reg | reg_64 | reg_encode(9) | 210)

#define reg_r10b            (reg | reg_8 | reg_encode(10) | 211)
#define reg_r10w            (reg | reg_16 | reg_encode(10) | 212)
#define reg_r10d            (reg | reg_32 | reg_encode(10) | 213)
#define reg_r10             (reg | reg_64 | reg_encode(10) | 214)

#define reg_r11b            (reg | reg_8 | reg_encode(11) | 215)
#define reg_r11w            (reg | reg_16 | reg_encode(11) | 216)
#define reg_r11d            (reg | reg_32 | reg_encode(11) | 217)
#define reg_r11             (reg | reg_64 | reg_encode(11) | 218)

#define reg_r12b            (reg | reg_8 | reg_encode(12) | 219)
#define reg_r12w            (reg | reg_16 | reg_encode(12) | 220)
#define reg_r12d            (reg | reg_32 | reg_encode(12) | 221)
#define reg_r12             (reg | reg_64 | reg_encode(12) | 222)

#define reg_r13b            (reg | reg_8 | reg_encode(13) | 223)
#define reg_r13w            (reg | reg_16 | reg_encode(13) | 224)
#define reg_r13d            (reg | reg_32 | reg_encode(13) | 225)
#define reg_r13             (reg | reg_64 | reg_encode(13) | 226)

#define reg_r14b            (reg | reg_8 | reg_encode(14) | 227)
#define reg_r14w            (reg | reg_16 | reg_encode(14) | 228)
#define reg_r14d            (reg | reg_32 | reg_encode(14) | 229)
#define reg_r14             (reg | reg_64 | reg_encode(14) | 230)

#define reg_r15b            (reg | reg_8 | reg_encode(15) | 231)
#define reg_r15w            (reg | reg_16 | reg_encode(15) | 232)
#define reg_r15d            (reg | reg_32 | reg_encode(15) | 233)
#define reg_r15             (reg | reg_64 | reg_encode(15) | 234)

#define reg_cs              (reg | reg_seg2 | 235)
#define reg_ss              (reg | reg_seg2 | 236)
#define reg_ds              (reg | reg_seg2 | 237)
#define reg_es              (reg | reg_seg2 | 238)
#define reg_fs              (reg | reg_seg3 | 239)
#define reg_gs              (reg | reg_seg3 | 240)

#define reg_cr0             (reg | reg_crl | reg_encode(0) | 241)
#define reg_cr1             (reg | reg_crl | reg_encode(1) | 242)
#define reg_cr2             (reg | reg_crl | reg_encode(2) | 243)
#define reg_cr3             (reg | reg_crl | reg_encode(3) | 244)
#define reg_cr4             (reg | reg_crl | reg_encode(4) | 245)
#define reg_cr5             (reg | reg_crl | reg_encode(5) | 246)
#define reg_cr6             (reg | reg_crl | reg_encode(6) | 247)
#define reg_cr7             (reg | reg_crl | reg_encode(7) | 248)
#define reg_cr8             (reg | reg_crh | reg_encode(0) | 249)
#define reg_cr9             (reg | reg_crh | reg_encode(1) | 250)
#define reg_cr10            (reg | reg_crh | reg_encode(2) | 251)
#define reg_cr11            (reg | reg_crh | reg_encode(3) | 252)
#define reg_cr12            (reg | reg_crh | reg_encode(4) | 253)
#define reg_cr13            (reg | reg_crh | reg_encode(5) | 254)
#define reg_cr14            (reg | reg_crh | reg_encode(6) | 255)
#define reg_cr15            (reg | reg_crh | reg_encode(7) | 256)

#define reg_xmm0            (reg | reg_x | reg_encode(0) | 257)
#define reg_xmm1            (reg | reg_x | reg_encode(1) | 258)
#define reg_xmm2            (reg | reg_x | reg_encode(2) | 259)
#define reg_xmm3            (reg | reg_x | reg_encode(3) | 260)
#define reg_xmm4            (reg | reg_x | reg_encode(4) | 261)
#define reg_xmm5            (reg | reg_x | reg_encode(5) | 262)
#define reg_xmm6            (reg | reg_x | reg_encode(6) | 263)
#define reg_xmm7            (reg | reg_x | reg_encode(7) | 264)
#define reg_xmm8            (reg | reg_x | reg_encode(8) | 265)
#define reg_xmm9            (reg | reg_x | reg_encode(9) | 266)
#define reg_xmm10           (reg | reg_x | reg_encode(10) | 267)
#define reg_xmm11           (reg | reg_x | reg_encode(11) | 268)
#define reg_xmm12           (reg | reg_x | reg_encode(12) | 269)
#define reg_xmm13           (reg | reg_x | reg_encode(13) | 270)
#define reg_xmm14           (reg | reg_x | reg_encode(14) | 271)
#define reg_xmm15           (reg | reg_x | reg_encode(15) | 272)

/* all identifiers end up in the name table: instruction mnemonics, pseudo ops, symbol names,
   and any other token that isn't single character, or a number, or a register. */

struct name
{
    struct name        * link;
    char               * data;
    unsigned             hash;
    int                  length;

    struct obj_symbol  * symbol;
    void               * insn_entries; /* for instruction mnemonics */
    int               (* pseudo)();  /* for pseudo ops */
    int                  token;       /* for keywords/registers/other */
};

/* the name table is a hash table of linked lists of struct name's */

#define nr_name_buckets     1024

/* operands come in four flavors */

#define operand_none        0
#define operand_reg         1
#define operand_mem         2
#define operand_imm         3

struct operand
{
    int                  kind;
    int                  reg;       /* base register, or register operand */
    int                  rip;       /* rip-relative addressing? */
    int                  index;     /* index register */
    int                  scale;     /* 1, 2, 4, or 8 */

    struct obj_symbol  * symbol;
    long                 offset;    /* displacement/immediate/rel. address */

    long                 flags;     /* classification flags */
};

/* operand classification flags, 64-bit to prevent overflow */

#define o_imm_8             0x0000000000000001l /* 8-bit immediate (signed and unsigned) */
#define o_imm_s8            0x0000000000000002l /* 8-bit signed immediate (only) */
#define o_imm_u8            0x0000000000000004l /* 8-bit unsigned immediate (only) */

#define o_imm_16            0x0000000000000008l
#define o_imm_s16           0x0000000000000010l
#define o_imm_u16           0x0000000000000020l

#define o_imm_32            0x0000000000000040l
#define o_imm_s32           0x0000000000000080l
#define o_imm_u32           0x0000000000000100l

#define o_imm_64            0x0000000000000200l
#define o_imm_u64           0x0000000000000400l

#define o_imm               (o_imm_8 | o_imm_16 | o_imm_32 | o_imm_64)

/* memory operands */

#define o_mem_8             0x0000000000000800l
#define o_mem_16            0x0000000000001000l
#define o_mem_32            0x0000000000002000l
#define o_mem_64            0x0000000000004000l
#define o_mem_128           0x0000000000008000l

#define o_mem_any           (o_mem_8 | o_mem_16 | o_mem_32 | o_mem_64 | o_mem_128)

/* memory addressing modes */

#define o_addr_16           0x0000000000010000l /* 16-bit addressing */
#define o_addr_32           0x0000000000020000l /* 32-bit addressing */
#define o_addr_64           0x0000000000040000l /* 64-bit addressing (rip-relative is here too) */

/* register operands */

#define o_reg_8             0x0000000000080000l
#define o_reg_16            0x0000000000100000l
#define o_reg_32            0x0000000000200000l
#define o_reg_64            0x0000000000400000l

#define o_reg_gp            (o_reg_8 | o_reg_16 | o_reg_32 | o_reg_64)

#define o_reg_x             0x0000000000800000l /* xmm register */

#define o_reg_control       0x0000000100000000l /* cr register */

/* encoding/instruction-specific flags.
   these are used for two purposes:
   1. to specify which bits of the instruction should be stuffed
      with register encodings (i_endreg/i_midreg/i_modrm).
   2. to specify which size register operand should be accepted
      as an immediate value (i_mem_imm).
   the other flags are for other special purposes.
   note that none of the flags below are ever cleared by classify(). */

#define o_i_endreg          0x0000000200000000l /* reg is encoded in opcode[2:0] (plus rex.b) */
#define o_i_midreg          0x0000000400000000l /* reg is encoded in mod/rm[5:3] (plus rex.r) */
#define o_i_modrm           0x0000000800000000l /* operand is encoded as a mod/rm field */

#define o_i_mem_imm         0x0000001000000000l /* memory/immediate operand allowed */
#define o_i_mid_opcode      0x0000002000000000l /* use reg_decode(reg) in the middle 3 bits of opcode */
#define o_i_rel             0x0000004000000000l /* operand is a relative address, not an immediate value */
#define o_i_rex             0x0000008000000000l /* force a rex prefix */

/* instruction flags, 64-bit to prevent overflow */

#define i_long_only         0x0000010000000000l /* instruction only available in 64-bit mode */
#define i_no_bits_16        0x2000000000000000l /* instruction not available in .bits 16 */
#define i_no_bits_32        0x4000000000000000l /* instruction not available in .bits 32 */

/* instructions are a sequence of bytes and bits, encoded in 'flags'
   and 'opcodes'. the opcodes are emitted first, with the instruction-
   specific bits of the first one applied. any prefixes are emitted
   *before* the opcodes. */

struct insn
{
    struct insn        * next;
    int                  nr_opcodes;
    char                 opcodes[max_insn_opcodes];
    int                  nr_operands;
    long                 operand_flags[max_operands];
    long                 flags;
    struct name        * name;
};

extern int               line_number;
extern char            * output_path;
extern char            * list_path;
extern char           ** input_paths;
extern int               token;
extern struct name     * name_token;
extern long              number_token;
extern char              input_line[];
extern char            * input_pos;
extern file            * list_file;
extern file            * output_file;
extern int               segment;
extern int               text_bytes;
extern int               data_bytes;
extern int               nr_symbols;
extern int               nr_symbol_changes;
extern int               nr_relocs;
extern int               name_bytes;
extern int               base_address;
extern int               bits;
extern struct insn     * insn;
extern struct operand    operands[];
extern int               nr_operands;
extern struct obj_header header;

extern struct name     * lookup_name();
extern long              constant_expression();
extern long              classify();
extern                   pseudo_byte();
extern                   pseudo_word();
extern                   pseudo_dword();
extern                   pseudo_qword();
extern                   pseudo_align();
extern                   pseudo_skip();
extern                   pseudo_fill();
extern                   pseudo_ascii();
extern                   pseudo_global();
extern                   pseudo_text();
extern                   pseudo_data();
extern                   pseudo_bss();
extern                   pseudo_org();
extern                   pseudo_bits();

#ifdef __stdc__
extern void error(char *, ...);
#endif

/* nas.c */

int                 bits = 64;                          /* .bits <x> */
int                 segment = obj_symbol_seg_text;      /* .text or .data? */
int                 text_bytes;                         /* current text segment position */
int                 data_bytes;                         /* current data segment position */
int                 name_bytes;                         /* current name bytes (last pass only) */
int                 nr_relocs;                          /* number of relocations */
int                 nr_symbols;                         /* number of symbols */
int                 pass;                               /* between first_pass .. final_pass */
char             ** input_paths;                        /* array of input path names */
int                 input_index = -1;                   /* current index, -1 means "the beginning" */
file              * input_file;                         /* current input file */
char                input_line[max_input_line];         /* current input line */
char              * input_pos = input_line;             /* position on that line */
int                 line_number;                        /* current line number */
char              * output_path = NULL;                 /* output file name (-o) */
file              * output_file;                        /* output file handle */
char              * list_path = NULL;                   /* listing file name (-l) */
file              * list_file;                          /* listing file handle if user requested a listing file */
int                 token;                              /* current token */
struct name       * name_token;                         /* name of most recent name or pseudo */
long                number_token;                       /* value of most recent numeric token */
int                 nr_symbol_changes;                  /* symbols defined/changed this pass */
struct obj_header   header;                             /* header to use for final pass output */
struct insn       * insn;                               /* instruction being encoded */
int                 nr_operands;                        /* number of operands to current instruction */
struct operand      operands[max_operands];             /* the operands themselves */

/* report an error, clean up the output(s), and exit */
#ifdef __stdc__
void error(char * fmt, ...)
#else
error(fmt)
char * fmt;
#endif
{
    va_list ap;
    
    if (input_index >= 0) {
        fprintf(stderr, "%s:%d: ", input_paths[input_index], line_number);
        
        if (input_line[0]) {
            int length = strlen(input_line);
            while (length && isspace(input_line[length - 1])) length--;
            fprintf(stderr, "(%.*s): ", length, input_line);
        }
    }

    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);

    if (output_file) {
        ftruncate(fileno(output_file), 0);
        fclose(output_file);
        unlink(output_path);
    }

    if (list_file) {
        ftruncate(fileno(list_file), 0);
        fclose(list_file);
        unlink(list_path);
    }

    exit(1);
}

static
assemble()
{
    int i;

    input_index = -1;
    nr_symbol_changes = 0;
    text_bytes = 0;
    data_bytes = 0;
    nr_relocs = 0;
    name_bytes = 0;

    next_line();

    for (;;) {
        if (token == 0) break;

        if (token == name) {
            if (*input_pos == ':') {
                /* label definition */
                scan();
                if (name_token->symbol == NULL) {
                    name_token->symbol = (struct obj_symbol *) allocate(sizeof(struct obj_symbol));
                    name_token->symbol->flags = 0;
                    nr_symbols++;
                } else if (name_token->symbol->flags & obj_symbol_defined) {
                    error("symbol already defined");
                }
                
                name_token->symbol->flags |= obj_symbol_defined;
                obj_symbol_set_seg(*name_token->symbol, segment);

                if (segment == obj_symbol_seg_text) {
                    if (name_token->symbol->value != text_bytes) nr_symbol_changes++;
                    name_token->symbol->value = text_bytes;
                } else if (segment == obj_symbol_seg_data) {
                    if (name_token->symbol->value != data_bytes) nr_symbol_changes++;
                    name_token->symbol->value = data_bytes;
                }

                scan();
            } else {
                /* instruction mnemonic */
                for (insn = name_token->insn_entries; insn; insn = insn->next) {
                    if ((bits == 16) && (insn->flags & i_no_bits_16)) continue;
                    if ((bits == 32) && (insn->flags & i_no_bits_32)) continue;
                    if ((bits < 64) && (insn->flags & i_long_only)) continue;

                    scan();
                    nr_operands = 0;

                    for (i = 0; i < max_operands; i++) {
                        if (insn->operand_flags[i]) {
                            operand(i);
                            nr_operands++;
                        } else
                            break;
                    }

                    if (token != '\n') error("trailing garbage");

                    if (nr_operands != insn->nr_operands) continue;

                    for (i = 0; i < insn->nr_operands; i++)
                        if (!(insn->operand_flags[i] & operands[i].flags)) goto mismatch;

                    encode(insn);
                    break;
                    
                    mismatch: ;
                }

                if (insn == null) error("invalid instruction");
            }
        } else if (token == pseudo) {
            scan();
            name_token->pseudo();
        } else if (token == '\n') {
            scan();
        } else
            error("syntax error");
    }
}

int
main(argc, argv)
    char ** argv;
{
    char * output_path = NULL;
    char * list_path = NULL;
    int opt;

    while ((opt = getopt(argc, argv, "o:l:")) != -1) {
        switch (opt)
        {
        case 'o':
            output_path = optarg;
            break;

        case 'l':
            list_path = optarg;
            break;

        default:
            exit(1);
        }
    }

    input_paths = &argv[optind];
    if (*input_paths == null) error("no input file(s) specified");

    if (output_path == null) error("no output file (-o) specified");
    output_file = fopen(output_path, "w");
    if (output_file == null) error("can't open output file '%s'", output_path);

    if (list_path) {
        list_file = fopen(list_path, "w");
        if (list_file == null) error("can't open list file '%s'", list_path);
    }

    /* assembly is in minimum three passes:
       first_pass:      collect symbol data
       first_pass + n:  repeat until symbols stabilize
       final_pass:      assemble to output file */

    load_names();
    pass = first_pass;
    assemble();

    do {
        pass++;
        if (pass == final_pass) error("too many passes");
        assemble();
    } while (nr_symbol_changes);

    header.magic = obj_magic;
    header.text_bytes = text_bytes;
    header.data_bytes = data_bytes;
    header.nr_symbols = nr_symbols;
    header.nr_relocs = nr_relocs;
    header.name_bytes = name_bytes;
    header.reserved = 0;

    if (fseek(output_file, 0, seek_set)) error("can't seek output file");
    output(0, &header, sizeof(struct obj_header));

    exit(0);
}


/* name.c */

/* guaranteed-not-to-fail allocation, sort of */

static char *
allocate(bytes)
    int bytes;
{
    char * p = malloc(bytes);

    if (p == null) error("out of memory");
    return p;
}

static struct name * buckets[nr_name_buckets];

/* return the name entry for the string given, creating one if necessary.
   this is basically a copy of stringize() from symbol.c in the c compiler. */

struct name *
lookup_name(data, length)
    char * data;
    int    length;
{
    struct name ** namep;
    struct name  * name;
    unsigned       hash;
    int            i; 

    for (i = 0, hash = 0; i < length; i++) {
        hash <<= 4;
        hash ^= (data[i] & 0xff);
    }

    i = hash % nr_name_buckets;
    for (namep = &(buckets[i]); (name = *namep); namep = &((*namep)->link)) {
        if (name->length != length) continue;
        if (name->hash != hash) continue;
        if (memcmp(name->data, data, length)) continue;

        *namep = name->link;        /* move to top for lru */
        name->link = buckets[i];
        buckets[i] = name;

        return name;
    }

    name = (struct name *) allocate(sizeof(struct name));
    name->link = buckets[i];
    buckets[i] = name;
    name->hash = hash;
    name->length = length;
    name->symbol = null;
    name->insn_entries = null;
    name->pseudo = null;
    name->token = 0;
    name->data = allocate(length + 1);
    memcpy(name->data, data, length);
    name->data[length] = 0;

    return name;
}

/* this function is called when a symbol is referenced, and does the necessary housekeeping.
   on return, name->symbol has valid data for the caller.
   note: inside the assembler, obj_symbol.index refers to the symbol index that will be
   assigned to the symbol, not the index into the name table as it means on disk! */

reference(name)
    struct name * name;
{
    int position;

    if (pass == first_pass) {
        if (name->symbol == null) {
            name->symbol = (struct obj_symbol *) allocate(sizeof(struct obj_symbol));
            name->symbol->flags = 0;
            nr_symbols++;
        }

        if (!(name->symbol->flags & obj_symbol_defined))
            obj_symbol_set_seg(*name->symbol, obj_symbol_seg_unknown);
    }

    if (pass == final_pass) {
        if (name->symbol == null)
            error("symbol not found");

        if (!(name->symbol->flags & obj_symbol_defined)) {
            position = obj_symbol_offset(header, name->symbol->index);
            output(position, name->data, name->length + 1);
            name_bytes += name->length + 1;
        }
    }

    if (name->symbol->index == 0) {
        name->symbol->index = name_bytes;
        name_bytes += name->length + 1;
    }
}

static struct {
    char * text;
    int token;
} tokens[] = {
    { "byte", byte },
    { "word", word },
    { "dword", dword },
    { "qword", qword },
    { "rip", reg_rip },

    { "al", reg_al },       { "ah", reg_ah },       { "ax", reg_ax },       { "eax", reg_eax },     { "rax", reg_rax },
    { "bl", reg_bl },       { "bh", reg_bh },       { "bx", reg_bx },       { "ebx", reg_ebx },     { "rbx", reg_rbx },
    { "cl", reg_cl },       { "ch", reg_ch },       { "cx", reg_cx },       { "ecx", reg_ecx },     { "rcx", reg_rcx },
    { "dl", reg_dl },       { "dh", reg_dh },       { "dx", reg_dx },       { "edx", reg_edx },     { "rdx", reg_rdx },
    { "bpl", reg_bpl },     { "bp", reg_bp },       { "ebp", reg_ebp },     { "rbp", reg_rbp },
    { "spl", reg_spl },     { "sp", reg_sp },       { "esp", reg_esp },     { "rsp", reg_rsp },
    { "sil", reg_sil },     { "si", reg_si },       { "esi", reg_esi },     { "rsi", reg_rsi },
    { "dil", reg_dil },     { "di", reg_di },       { "edi", reg_edi },     { "rdi", reg_rdi },

    { "r8b", reg_r8b },     { "r8w", reg_r8w },     { "r8d", reg_r8d },     { "r8", reg_r8 },
    { "r9b", reg_r9b },     { "r9w", reg_r9w },     { "r9d", reg_r9d },     { "r9", reg_r9 },
    { "r10b", reg_r10b },   { "r10w", reg_r10w },   { "r10d", reg_r10d },   { "r10", reg_r10 },
    { "r11b", reg_r11b },   { "r11w", reg_r11w },   { "r11d", reg_r11d },   { "r11", reg_r11 },
    { "r12b", reg_r12b },   { "r12w", reg_r12w },   { "r12d", reg_r12d },   { "r12", reg_r12 },
    { "r13b", reg_r13b },   { "r13w", reg_r13w },   { "r13d", reg_r13d },   { "r13", reg_r13 },
    { "r14b", reg_r14b },   { "r14w", reg_r14w },   { "r14d", reg_r14d },   { "r14", reg_r14 },
    { "r15b", reg_r15b },   { "r15w", reg_r15w },   { "r15d", reg_r15d },   { "r15", reg_r15 },

    { "cs", reg_cs },       { "ss", reg_ss },       { "ds", reg_ds },       { "es", reg_es },
    { "fs", reg_fs },       { "gs", reg_gs },

    { "cr0", reg_cr0 },     { "cr1", reg_cr1 },     { "cr2", reg_cr2 },     { "cr3", reg_cr3 },
    { "cr4", reg_cr4 },     { "cr5", reg_cr5 },     { "cr6", reg_cr6 },     { "cr7", reg_cr7 },
    { "cr8", reg_cr8 },     { "cr9", reg_cr9 },     { "cr10", reg_cr10 },   { "cr11", reg_cr11 },
    { "cr12", reg_cr12 },   { "cr13", reg_cr13 },   { "cr14", reg_cr14 },   { "cr15", reg_cr15 },

    { "xmm0", reg_xmm0 },   { "xmm1", reg_xmm1 },   { "xmm2", reg_xmm2 },   { "xmm3", reg_xmm3 },
    { "xmm4", reg_xmm4 },   { "xmm5", reg_xmm5 },   { "xmm6", reg_xmm6 },   { "xmm7", reg_xmm7 },
    { "xmm8", reg_xmm8 },   { "xmm9", reg_xmm9 },   { "xmm10", reg_xmm10 }, { "xmm11", reg_xmm11 },
    { "xmm12", reg_xmm12 }, { "xmm13", reg_xmm13 }, { "xmm14", reg_xmm14 }, { "xmm15", reg_xmm15 }
};

#define nr_tokens (sizeof(tokens)/sizeof(*tokens))

struct {
    char   * text;
    int  ( * handler )();
} pseudos[] = {
    { "byte", pseudo_byte },
    { "word", pseudo_word },
    { "dword", pseudo_dword },
    { "qword", pseudo_qword },
    { "ascii", pseudo_ascii },
    { "global", pseudo_global },
    { "align", pseudo_align },
    { "skip", pseudo_skip },
    { "fill", pseudo_fill },
    { "text", pseudo_text },
    { "data", pseudo_data },
    { "bss", pseudo_bss },
    { "org", pseudo_org },
    { "bits", pseudo_bits }
};

#define nr_pseudos (sizeof(pseudos)/sizeof(*pseudos))

load_names()
{
    struct name * name;
    int           i;

    for (i = 0; i < nr_tokens; i++) {
        name = lookup_name(tokens[i].text, strlen(tokens[i].text));
        name->token = tokens[i].token;
    }

    for (i = 0; i < nr_pseudos; i++) {
        name = lookup_name(pseudos[i].text, strlen(pseudos[i].text));
        name->token = pseudo;
        name->pseudo = pseudos[i].handler;
    }
}


/* input.c */

/* the listing facility is essentially a coroutine, with entry points
   at list_byte() and list_line(), with a collection of state variables. */

static char * list_name;
static int    list_address = no_address;            /* address this line starts at */
static int    nr_list_bytes;                        /* number of bytes emitted this insn */
static char   list_bytes[max_insn_length];          /* buffer */

list_byte(b)
{
    if (list_address == no_address)
        list_address = (segment == obj_symbol_seg_text) ? text_bytes : data_bytes;

    if (nr_list_bytes < max_insn_length)
        list_bytes[nr_list_bytes] = b;

    nr_list_bytes++;
}

/* two simple helper functions for list_line() */

static
pad(n)
{
    while (n--) fputc(' ', list_file);
}


static 
bytes(n, idx)
    int * idx;
{
    int i;

    for (i = 0; i < n; i++) {
        if (*idx < nr_list_bytes) {
            fprintf(list_file, "%02x", list_bytes[*idx] & 0xff);
            (*idx)++;
        } else
            pad(2);
    }
}

/* the first thing next_line() does is invoke list_line() after every line 
   processed (actually, right before reading any new line, except the first).
   provided it's the final pass and we're generating a listing, that is. */

static 
list_line()
{
    int i = 0;

    if (input_paths[input_index] != list_name) {
        list_name = input_paths[input_index];
        fprintf(list_file, "\n%s\n\n", list_name);
    }

    fprintf(list_file, "%5d ", line_number);

    if (list_address != no_address) {
        fprintf(list_file, "%07x ", list_address);
        bytes(8, &i);
        fprintf(list_file, "  %s", input_line);

        if (i < nr_list_bytes) {
            pad(14);
            bytes(7, &i);
            if (i < nr_list_bytes) fprintf(list_file, "..");
            fputc('\n', list_file);
        }
    } else {
        pad(26);
        fprintf(list_file, "%s", input_line);
    }

    nr_list_bytes = 0;
    list_address = no_address;
}

/* return the next line of input, or return zero if there isn't another. */

static
next_line()
{
    static file * file;

    if ((input_index >= 0) && list_file && (pass == final_pass)) list_line();

    for (;;) {
        if (file == null) {
            input_index++;
            if (input_paths[input_index] != null) {
                file = fopen(input_paths[input_index], "r");
                if (file == null) error("can't open input file");
            } else
                return 0;

            line_number = 0;
        }

        if (fgets(input_line, max_input_line, file) != null) {
            line_number++;
            input_pos = input_line;
            scan();
            return 1;
        } else {
            fclose(file);
            file = null;
        }
    }
}

/* scan the next token from the input line. comments are eliminated.
   if the line is exhausted, token will be '\n'. */

scan()
{
    static char token_data[max_input_line];
    int         i = 0;
    int         length;
    struct name * name;

    while (isspace(*input_pos) && (*input_pos != '\n')) input_pos++;

    if (isascii(*input_pos) && (isprint(*input_pos)) && !isalnum(*input_pos)) {
        if (*input_pos == ';') {
            /* comment */
            input_pos += strlen(input_pos);
            return scan();
        }

        token = *input_pos;
        input_pos++;
    } else if (isalpha(*input_pos)) {
        while (isalnum(*input_pos) || (*input_pos == '_'))
            token_data[i++] = *input_pos++;

        token = name;
        name_token = lookup_name(token_data, i);

        if (name_token->token) token = name_token->token;
    } else if (isdigit(*input_pos) || (*input_pos == '$')) {
        long value;
        char * endptr;
        int base = 10;

        if (*input_pos == '0') base = 8;
        if ((*input_pos == '0') && (tolower(input_pos[1]) == 'x')) base = 16;

        value = strtol(input_pos, &endptr, base);
        if (endptr == input_pos) error("invalid number");
        input_pos = endptr;

        token = number;
        number_token = value;
    } else if (*input_pos == '\0') {
        token = '\n';
    } else
        error("invalid token");
}

/* evaluate a constant expression, which for now is just a number. */

long
constant_expression()
{
    long result;

    if (token == number) {
        result = number_token;
        scan();
        return result;
    }

    error("number expected");
    return 0; /* not reached */
}

/* given an offset (displacement/immediate/relative address), determine what
   size(s) it can be encoded as. this only checks for overflow, it does not
   care about symbol status. */

long
classify(offset)
    long offset;
{
    long flags = 0;

    if ( (offset >= -128) && (offset <= 127) ) flags |= o_imm_8 | o_imm_s8;
    if ( (offset >= 0) && (offset <= 255) ) flags |= o_imm_8 | o_imm_u8;

    if ( (offset >= -32768) && (offset <= 32767) ) flags |= o_imm_16 | o_imm_s16;
    if ( (offset >= 0) && (offset <= 65535) ) flags |= o_imm_16 | o_imm_u16;

    if ( (offset >= int_min) && (offset <= int_max) ) flags |= o_imm_32 | o_imm_s32;
    if ( (offset >= 0) && (offset <= uint_max) ) flags |= o_imm_32 | o_imm_u32;

    flags |= o_imm_64;

    return flags;
}

/* evaluate an expression, which can be a symbol, number, or a sum/difference
   of them. we're keeping it simple with only +/- for now, but can (and will)
   be expanded with a few primitive operators later. */

static
expression(n)
{
    int sign = 1;

    if (token == '-') {
        sign = -1;
        scan();
    }

    for (;;) {
        switch (token) {
        case name:
            reference(name_token);

            if ( (name_token->symbol->flags & obj_symbol_defined)
              && (obj_symbol_get_seg(*(name_token->symbol)) == obj_symbol_seg_abs) ) {
                number_token = name_token->symbol->value; /* and fall through to number */
            } else if ( operands[n].symbol
                     && (sign == -1)
                     && (operands[n].symbol->flags & obj_symbol_defined)
                     && (name_token->symbol->flags & obj_symbol_defined)
                     && (obj_symbol_get_seg(*(name_token->symbol)) == obj_symbol_get_seg(*(operands[n].symbol))) ) {
                /* difference of symbols in the same segment */
                number_token = operands[n].symbol->value - name_token->symbol->value;
                operands[n].symbol = null; /* clear the symbol in the operand */
                sign = 1;
            } else {
                if (operands[n].symbol) error("can't mix symbols in expressions");

                if (sign == -1) error("can't negate symbols yet");

                operands[n].symbol = name_token->symbol;
                if (operands[n].rip) operands[n].symbol = null;
            }

            scan();
            break;

        case number:
            operands[n].offset += sign * number_token;
            scan();
            break;

        default:
            return;
        }

        if (token == '+') {
            sign = 1;
            scan();
        } else if (token == '-') {
            sign = -1;
            scan();
        } else
            return;
    }
}

/* handles operands specified by register (e.g. "eax" or "al") */

static
reg_operand(n)
{
    operands[n].kind = operand_reg;
    operands[n].reg = token;

    if (token & reg_8) operands[n].flags |= o_reg_8;
    if (token & reg_16) operands[n].flags |= o_reg_16;
    if (token & reg_32) operands[n].flags |= o_reg_32;
    if (token & reg_64) operands[n].flags |= o_reg_64;
    if (token & reg_x) operands[n].flags |= o_reg_x;
    if (token & reg_crl) operands[n].flags |= o_reg_control;
    if (token & reg_crh) operands[n].flags |= o_reg_control;

    scan();
}

/* handles operands of the form <size> <expression> (e.g. "byte foo") */

static
imm_operand(n)
{
    struct operand saved_operand;
    int rel8 = 0;

    operands[n].kind = operand_imm;
    expression(n);

    operands[n].flags |= classify(operands[n].offset);
    if (operands[n].symbol) operands[n].flags &= ~o_imm_8;
    if (operands[n].symbol && (bits > 16)) operands[n].flags &= ~o_imm_16;

    /* this is a roundabout way of determining if the operand describes a 
       known target that can be reached by a short (8-bit relative) jump. */

    memcpy(&saved_operand, &operands[n], sizeof(struct operand));
    resolve(n, o_imm_64, 2); 
    if ((operands[n].symbol == null) && (operands[n].offset >= schar_min) && (operands[n].offset <= schar_max)) rel8++;
    memcpy(&operands[n], &saved_operand, sizeof(struct operand));
    if (rel8) operands[n].flags |= o_rel_8;
}

/* handles memory operands of the form <size> [<expression>] (e.g. "dword [eax+ecx*4+foo]") */

static
mem_operand(n)
{
    switch (token) {
    case byte:
        operands[n].flags |= o_mem_8;
        break;
    case word:
        if (bits == 64) operands[n].flags |= o_mem_16 | o_mofs_16;
        else operands[n].flags |= o_mem_16;
        break;
    case dword:
        if (bits == 64) operands[n].flags |= o_mem_32 | o_mofs_32;
        else operands[n].flags |= o_mem_32;
        break;
    case qword:
        operands[n].flags |= o_mem_64 | o_mofs_64;
        break;
    }

    scan();
    operands[n].kind = operand_mem;

    if (token != '[') error("expected opening bracket '['");
    scan();

    if (token == reg_rip) {
        operands[n].rip = 1;
        scan();
        expression(n);
        operands[n].flags |= o_addr_64;
    } else if ((token & reg_gp) || (token == ',')) {
        if (token & reg_gp) {
            operands[n].reg = token;
            scan();
        }

        if (token == ',') {
            scan();
            if (token & reg_gp) {
                operands[n].index = token;
                scan();

                if (token == '*') {
                    scan();
                    if (token != number) error("missing scale factor");
                    switch (number_token) {
                    case 1:
                    case 2:
                    case 4:
                    case 8:
                        operands[n].scale = number_token;
                        break;
                    default:
                        error("invalid scale factor");
                    }
                    scan();
                }
            } else
                error("register expected");
        }

        if (token != ']') {
            expression(n);
            if (token != ']') error("expected closing bracket ']'");
        }

        scan();

        if ((bits == 16) || (bits == 32)) operands[n].flags |= (bits == 16) ? o_addr_16 : o_addr_32;
        else if (bits == 64) operands[n].flags |= o_addr_64;
    } else {
        expression(n);
        if (token != ']') error("expected closing bracket ']'");
        scan();

        if ((bits == 16) || (bits == 32)) operands[n].flags |= (bits == 16) ? o_addr_16 : o_addr_32;
        else if (bits == 64) operands[n].flags |= o_addr_64;

        /* direct displacements are special: they are an offset with no base/index/scale. */

        if ((operands[n].symbol) || (operands[n].offset)) {
            if ((bits == 16) && (operands[n].flags & o_mem_16)) operands[n].flags |= o_mofs_16;
            if ((bits == 32) && (operands[n].flags & o_mem_32)) operands[n].flags |= o_mofs_32;
            if ((bits == 64) && (operands[n].flags & o_mem_64)) operands[n].flags |= o_mofs_64;
        }
    }
}


/* reads one operand. */

operand(n)
{
    operands[n].reg = none;
    operands[n].rip = 0;
    operands[n].index = none;
    operands[n].scale = 1;
    operands[n].symbol = null;
    operands[n].offset = 0;
    operands[n].flags = 0;

    if (token & reg)
        reg_operand(n);
    else {
        switch (token) {
        case byte:
        case word:
        case dword:
        case qword:
            if (*input_pos == '[')
                mem_operand(n);
            else
                imm_operand(n);

            break;

        default:
            imm_operand(n);
            break;
        }
    }

    if (token == ':') {
        /* segment prefix */

        if (!(operands[n].flags & (o_mem_any | o_mofs_8 | o_mofs_16 | o_mofs_32 | o_mofs_64))) 
            error("segment prefix on non-memory operand");
        
        operands[n].flags |= (operands[n].reg & reg_seg2) ? o_sreg2 : o_sreg3;
        operands[n].reg = token;
        scan();

        if (token != '[') error("expected opening bracket '['");
        scan();

        if (token == reg_rip)
            error("rip-relative addressing with segment prefix");
    }
}


/* pseudo.c */

/* .byte <byte> [ , <byte> ...] 
   .word <word> [ , <word> ...] 
   .dword <dword> [ , <dword> ...] 
   .qword <qword> [ , <qword> ...] */

static
pseudo_bwdq(flags)
    long flags;
{
    for (;;) {
        operand(0);

        if (operands[0].kind != operand_imm) 
            error("invalid operand");

        if ((operands[0].flags & flags) == 0)
            error("immediate value out of range");

        reloc(0, flags, 0);

        if (token == ',') {
            scan();
            continue;
        } else
            break;
    }

    if (token != '\n') error("trailing garbage");
    scan();
}

pseudo_byte() { pseudo_bwdq(o_imm_8); }
pseudo_word() { pseudo_bwdq(o_imm_16); }
pseudo_dword() { pseudo_bwdq(o_imm_32); }
pseudo_qword() { pseudo_bwdq(o_imm_64); }

/* .text / .data / .bss */

pseudo_text() { segment = obj_symbol_seg_text; scan(); }
pseudo_data() { segment = obj_symbol_seg_data; scan(); }
pseudo_bss() { segment = obj_symbol_seg_bss; scan(); }

/* .align <power-of-2> */

pseudo_align()
{
    int number;
    int log2 = 0;
    int bit = 1;
    struct name * name;

    if (token == name) {
        name = name_token;
        reference(name);
        scan();
        
        if (name->symbol->flags & obj_symbol_defined) error("symbol already defined");
        if (obj_symbol_get_seg(*name->symbol) != obj_symbol_seg_bss) error("not in .bss");
    }

    number = constant_expression();

    if (number != 0) {
        if ((number < 0) || (number > (1 << obj_align))) error("invalid alignment");
        
        while ((number & bit) != number) {
            log2++;
            bit <<= 1;
            if (!obj_symbol_valid_align(log2)) error("invalid alignment");
        }
    }

    if (token == name)
        obj_symbol_set_align(*name->symbol, log2);
    else {
        int bytes = (segment == obj_symbol_seg_text) ? text_bytes : data_bytes;
        int mask = (1 << log2) - 1;

        while (bytes & mask) {
            emit(0, 1);
            bytes++;
        }
    }

    if (token != '\n') error("trailing garbage");
    scan();
}

/* .skip <length> */

pseudo_skip()
{
    long length;
    
    length = constant_expression();
    if (token != '\n') error("trailing garbage");

    while (length--) emit(0, 1);

    scan();
}

/* .fill <length> , <fill> */

pseudo_fill()
{
    long length;
    char fill = 0;
    
    length = constant_expression();

    if (token != ',') error("missing fill value");
    scan();

    fill = constant_expression();
    if ((fill < -127) || (fill > 255)) error("invalid fill byte");

    while (length--) emit(fill, 1);

    if (token != '\n') error("trailing garbage");
    scan();
}

/* .org <address> */

pseudo_org()
{
    long address;

    address = constant_expression();

    if (segment == obj_symbol_seg_text) {
        if (address < text_bytes) error("cannot go backwards");
        while (text_bytes < address) emit(0, 1);
    } else {
        if (address < data_bytes) error("cannot go backwards");
        while (data_bytes < address) emit(0, 1);
    }

    if (token != '\n') error("trailing garbage");
    scan();
}

/* .ascii <string>
   a string is any collection of characters (except newline) delimited 
   by single or double quote. the scanner is bypassed since no other part
   of the assembler cares about strings. */

pseudo_ascii()
{
    int delimiter;

    operands[0].kind = operand_imm;
    operands[0].symbol = null;
    operands[0].flags = o_imm_8;

    delimiter = token;
    if ((delimiter != '\'') && (delimiter != '\"')) error("string expected");
    
    while ((*input_pos != '\n') && (*input_pos != delimiter)) {
        operands[0].offset = *input_pos;
        reloc(0, o_imm_8, 0);
        input_pos++;
    }

    if (*input_pos == delimiter)
        input_pos++;
    else
        error("missing closing delimiter");

    scan();
}

/* .global <name> - mark a symbol for external linkage */

pseudo_global()
{
    if (token != name) error("name expected");
    reference(name_token);
    name_token->symbol->flags |= obj_symbol_global;
    scan();
}

/* .bits <#> - set assembly mode */

pseudo_bits()
{
    long number;

    if (token != number) error("number expected");

    number = constant_expression();

    if ((number != 16) && (number != 32) && (number != 64)) error("invalid assembly mode");

    bits = number;

    if (token != '\n') error("trailing garbage");
    scan();
}


/* output.c */

/* write 'length' bytes from 'data' to the output file at 'position'.
   this is here mainly to check for errors. */

output(position, data, length)
    char * data;
{
    static int current_position = -1;

    if (position != current_position) {
        if (fseek(output_file, (long) position, seek_set))
            error("can't seek output file");

        current_position = position;
    }

    if (fwrite(data, sizeof(char), sizeof(char) * length, output_file) != (sizeof(char) * length))
        error("error writing output");

    current_position += length;
}

/* emit 1, 2, 4, or 8 bytes to the current output segment (text or data).
   on the final pass, actually writes to the file. bumps the counter. */

emit(l, length)
    long l;
{
    int  position;
    char b;

    while (length) {
        b = l & 0xff;
        if (pass == final_pass) list_byte(b);

        if (segment == obj_symbol_seg_text) {
            position = obj_text_offset(header) + text_bytes;
            if (text_bytes == max_bytes) error("text segment overflow");
            text_bytes++;
        } else {
            position = obj_data_offset(header) + data_bytes;
            if (data_bytes == max_bytes) error("data segment overflow");
            data_bytes++;
        }

        if (pass == final_pass) output(position, &b, 1);

        length--;
        l >>= 8;
    }
}

/* peer into the crystal ball and tell us how many immediate bytes are
   going to be emitted with this instruction. needed to properly compute
   rip-relative operands in the presence of trailing immediate bytes. */

crystal()
{
    long flags;
    int  i;
    int  count = 0;

    for (i = 0; i < nr_operands; i++) {
        flags = insn->operand_flags[i] & o_imm;
        if (flags && !(insn->operand_flags[i] & o_i_rel)) {
            if (flags & o_imm_8) count += 1;
            if (flags & o_imm_16) count += 2;
            if (flags & o_imm_32) count += 4;
            if (flags & o_imm_64) count += 8;
        }
    }

    return count;
}

/* compute an rip-relative operand, attempting to resolve symbols
   locally. assume rip is the current location counter plus 'offset'. 
   'flags' is one of o_imm_* to check that we don't overflow. */

resolve(n, flags, offset)
    long flags;
{
    int bytes = (segment == obj_symbol_seg_text) ? text_bytes : data_bytes;

    operands[n].offset -= offset;

    if (    operands[n].symbol 
        && (operands[n].symbol->flags & obj_symbol_defined)
        && (obj_symbol_get_seg(*operands[n].symbol) == segment) )
    {
        operands[n].offset += operands[n].symbol->value;
        operands[n].symbol = null;
    }

    if (operands[n].symbol == null) operands[n].offset -= bytes;
    if (!(classify(operands[n].offset) & flags)) error("relative address out of range");
}

/* output the value ('symbol' + 'offset') operands[n] to the current segment,
   and, if on the final pass, issue a relocation if necessary. */

reloc(n, flags, rel)
    long flags;
{
    struct obj_reloc reloc; 
    int              size = 0;
    int              position;

    if (flags & o_imm_8) size = obj_reloc_size_8;
    else if (flags & o_imm_16) size = obj_reloc_size_16;
    else if (flags & o_imm_32) size = obj_reloc_size_32;
    else if (flags & o_imm_64) size = obj_reloc_size_64;
    else error("invalid size flag for reloc");

    if (operands[n].symbol) {
        if (pass == final_pass) {
            reloc.flags = 0;
            obj_reloc_set_size(reloc, size);
            if (rel) reloc.flags |= obj_reloc_type_rel;
            if (flags & o_rel_8) reloc.flags |= obj_reloc_type_pc32;

            reloc.index = operands[n].symbol->index;
            reloc.target = (segment == obj_symbol_seg_text) ? text_bytes : data_bytes;
            reloc.reserved = 0;

            position = obj_reloc_offset(header, nr_relocs);
            output(position, &reloc, sizeof(struct obj_reloc));
        }
        
        nr_relocs++;
        emit(operands[n].offset, (1 << size));
    } else
        emit(operands[n].offset, (1 << size));
}

/* does the dirty work of encoding an operand[n] of 'insn' as a mod/rm field.
   'modrm' is the mod/rm container with the middle bits pre-filled.
   this is separated from encode() to keep the mess confined. */

#define set_mod(b,n) ((b) = (((b) & 0x3f) | (((n) & 0x03) << 6)))
#define set_rm(b,n) ((b) = (((b) & 0xf8) | ((n) & 0x07)))
#define set_sib_scale(b,n) ((b) |= (((n) & 0x03) << 6))
#define set_sib_base(b,n) ((b) |= ((n) & 0x07))
#define set_sib_index(b,n) ((b) |= (((n) & 0x07) << 3))

static struct {
    /* 16-bit base/index register combinations. */
    int reg;
    int index;
} addr_16[] = {
    { reg_bx, reg_si }, { reg_bx, reg_di }, { reg_bp, reg_si }, { reg_bp, reg_di },
    { reg_si, none }, { reg_di, none }, { reg_bp, none }, { reg_bx, none }
};

#define nr_addr_16 (sizeof(addr_16)/sizeof(*addr_16))

static
modrm(n, modrm)
    char modrm;
{
    long disp = 0;
    long flags = 0;
    char sib = 0;
    int  need_sib = 0;
    int  rel = 0;
    int  i;

    if (operands[n].symbol) rel++;

    if (operands[n].rip) {
        if (operands[n].offset || rel) set_mod(modrm, 2);
        set_rm(modrm, 5);
        disp = o_imm_32;
        rel++;
    } else if (operands[n].flags & o_addr_16) {
        int reg = operands[n].reg;
        int index = operands[n].index;

        for (i = 0; i < nr_addr_16; i++) {
            if ((reg == addr_16[i].reg) && (index == addr_16[i].index)) break;

            if (index && (index == addr_16[i].reg) && (reg == addr_16[i].index)) {
                reg = operands[n].index;
                index = operands[n].reg;
                break;
            }
        }

        if ((i == nr_addr_16) && (reg || index)) error("invalid 16-bit addressing mode");

        if ((reg == none) && (index == none)) {
            set_mod(modrm, 0);
            set_rm(modrm, 6);
            disp = o_imm_16;
        } else if ((reg == reg_bp) || (index == reg_bp)) {
            if ((operands[n].offset) || rel) disp = o_imm_8;
            set_rm(modrm, i);
        } else {
            if ((operands[n].offset) || rel) disp = o_imm_8;
            set_rm(modrm, i);
        }

        if (disp == o_imm_16) set_mod(modrm, 0);
        else if ((operands[n].offset == 0) && (rel == 0) && (reg != reg_bp) && (index != reg_bp)) set_mod(modrm, 0);
        else if (disp == o_imm_8) set_mod(modrm, 1);
        else set_mod(modrm, 2);
    } else {
        /* 32- and 64-bit addressing */
        switch (operands[n].disp) {
        case o_imm_8:
            set_mod(modrm, 1);
            break;
        case o_imm_s32:
        case o_imm_32:
            set_mod(modrm, 2);
            break;
        }

        if ((operands[n].index == none) && ((reg_decode(operands[n].reg) & 0x07) != 4)) /* xsp or r12x */ {
            set_rm(modrm, reg_decode(operands[n].reg));
        } else {
            need_sib++;
            set_rm(modrm, 4);

            if (operands[n].reg) set_sib_base(sib, reg_decode(operands[n].reg));
            else {
                set_mod(modrm, 0);
                set_sib_base(sib, 5);
                disp = o_imm_32;
            }

            if (operands[n].index) set_sib_index(sib, reg_decode(operands[n].index));
            else set_sib_index(sib, 4);

            switch (operands[n].scale) {
            case 1:
                set_sib_scale(sib, 0);
                break;
            case 2:
                set_sib_scale(sib, 1);
                break;
            case 4:
                set_sib_scale(sib, 2);
                break;
            case 8:
                set_sib_scale(sib, 3);
                break;
            }
        }

        if (disp == 0) {
            if ((operands[n].offset == 0) && (rel == 0) && (reg_decode(operands[n].reg) & 0x07) != 5) set_mod(modrm, 0);
            else if (classify(operands[n].offset) & o_imm_8) disp = o_imm_8;
            else disp = o_imm_32;
        }

        if (disp == o_imm_8) set_mod(modrm, 1);
        else if (disp == o_imm_32) set_mod(modrm, 2);
    }

    emit(modrm, 1);
    if (need_sib) emit(sib, 1);

    if (disp == 0) return;

    if (operands[n].rip)
        resolve(n, o_imm_32, 4);

    if (disp == o_imm_8) flags = o_imm_8;
    else if ((disp == o_imm_16) || (disp == o_imm_32)) flags = o_imm_32;

    reloc(n, flags, operands[n].rip);
}

/* encode the instruction pointed to by 'insn'.
   operands have already been fully parsed and matched. */

encode(insn)
    struct insn * insn;
{
    int i;
    char rex = 0;
    char byte;

    if ((bits == 64) && (insn->flags & i_long_only)) {
        if (insn->flags & o_i_rex) rex = 0x40;

        /* 1. general-purpose register operands, if they appear, issue a rex. */
        for (i = 0; i < nr_operands; i++) {
            if (operands[i].kind & (operand_reg | operand_mem)) {
                long flags = operands[i].flags & reg_size;

                if ((flags == o_reg_64) || (flags == o_mem_64)) rex |= 0x48;
                else if (flags == o_reg_32) rex |= 0x40;
            }
        }

        /* 2. look for r8-r15.
              a. if an operand is the target of opcode[2:0] (o_i_endreg), 
                 its high bit goes in rex.b.
              b. if an operand is the target of mod/rm[5:3] (o_i_midreg/o_i_modrm), 
                 its high bit goes in rex.r.
              c. if an operand is the index register of a sib byte (o_i_modrm), 
                 its high bit goes in rex.x. */

        for (i = 0; i < nr_operands; i++) {
            if (operands[i].kind == operand_reg) {
                if ((insn->operand_flags[i] & o_i_endreg) && (reg_decode(operands[i].reg) & 0x08)) rex |= 0x41;
                if ((insn->operand_flags[i] & o_i_midreg) && (reg_decode(operands[i].reg) & 0x08)) rex |= 0x44;
                if ((insn->operand_flags[i] & o_i_modrm) && (reg_decode(operands[i].reg) & 0x08)) rex |= 0x44;
            } else if (operands[i].kind == operand_mem) {
                if ((insn->operand_flags[i] & o_i_modrm)) {
                    if (operands[i].reg && (reg_decode(operands[i].reg) & 0x08)) rex |= 0x41;
                    if (operands[i].index && (reg_decode(operands[i].index) & 0x08)) rex |= 0x42;
                }
            }
        }

        /* 3. look for sil/dil/bpl/spl low-byte registers. if they appear, issue a rex. */
        for (i = 0; i < nr_operands; i++)
            if ((operands[i].kind == operand_reg) && (operands[i].reg & reg_low)) rex |= 0x40; /* new low-byte regs */

        /* for straight register operands, the corresponding rex bit differs depending on how they are to be encoded. */
        for (i = 0; i < nr_operands; i++) {
            if ((insn->operand_flags[i] & o_i_endreg) && (reg_decode(operands[i].reg) & 0x08)) rex |= 0x41;
            if ((insn->operand_flags[i] & o_i_midreg) && (reg_decode(operands[i].reg) & 0x08)) rex |= 0x44;
        }
    } else {
        /* non-64 bit modes */
        if (bits == 16) {
            if (insn->flags & (o_addr_32 | o_addr_64)) emit(0x67, 1); /* 0x67: address-size prefix */
            if (insn->flags & (o_reg_32 | o_reg_64 | o_mem_32 | o_mem_64)) emit(0x66, 1); /* 0x66: operand-size prefix */
        } else if (bits == 32) {
            if (insn->flags & (o_addr_16 | o_addr_64)) emit(0x67, 1);
            if (insn->flags & (o_reg_16 | o_reg_64 | o_mem_16 | o_mem_64)) emit(0x66, 1);
        }
    }

    /* 4. emit segment prefix if necessary. */
    for (i = 0; i < nr_operands; i++) {
        if (insn->operand_flags[i] & o_sreg2) {
            switch (operands[i].reg) {
            case reg_cs: emit(0x2e, 1); break;
            case reg_ss: emit(0x36, 1); break;
            case reg_ds: emit(0x3e, 1); break;
            case reg_es: emit(0x26, 1); break;
            }
        } else if (insn->operand_flags[i] & o_sreg3) {
            switch (operands[i].reg) {
            case reg_fs: emit(0x64, 1); break;
            case reg_gs: emit(0x65, 1); break;
            }
        }
    }

    /* 5. emit rex prefix. */
    if (rex) emit(rex, 1);

    /* 6. emit opcode(s).
       a. if there's an immediate register operand encoded in the 
          opcode (o_i_endreg), its low bits go in opcode[2:0].
       b. if there's a middle register operand encoded in the opcode (o_i_midreg), 
          its lower bits get stuffed in opcode[5:3] (its high bit, if any, being in rex.r).
       c. if there's a mod/rm field, go process that out-of-line */

    byte = insn->opcodes[0];

    for (i = 0; i < nr_operands; i++) {
        if (insn->operand_flags[i] & o_i_endreg)
            byte |= (reg_decode(operands[i].reg) & 0x07);

        if (insn->operand_flags[i] & o_i_midreg) 
            byte |= (reg_decode(operands[i].reg) & 0x07) << 3;
    }

    for (i = 0; i < insn->nr_opcodes; i++) {
        if ((i == 0) && (insn->flags & o_i_mid_opcode)) {
            byte |= (reg_decode(operands[0].reg) & 0x07) << 3;
            emit(byte, 1);
        } else if (i == 0) {
            emit(byte, 1);
        } else
            emit(insn->opcodes[i], 1);
    }

    for (i = 0; i < nr_operands; i++)
        if (insn->operand_flags[i] & o_i_modrm) {
            if (operands[i].kind == operand_reg) {                         
                set_mod(byte, 3);
                set_rm(byte, reg_decode(operands[i].reg));
                emit(byte, 1);
            } else
                modrm(i, byte);

            break;
        }

    /* 7. "immediate" operands are output last. this includes:
       a. actual immediates, handed to reloc() for processing,
       b. o_mofs_* operands, also given to reloc(),
       c. 8-byte relative addresses, which we emit directly */

    for (i = 0; i < nr_operands; i++) {
        if (insn->operand_flags[i] & o_i_mem_imm) {
            long flags = insn->operand_flags[i];

            if (flags & o_imm_8) reloc(i, o_imm_8, 0);
            else if (flags & o_imm_16) reloc(i, o_imm_16, 0);
            else if (flags & o_imm_32) reloc(i, o_imm_32, 0);
            else if (flags & o_imm_64) reloc(i, o_imm_64, 0);
            else if (flags & o_mofs_8) reloc(i, o_imm_8, 0);
            else if (flags & o_mofs_16) reloc(i, o_imm_16, 0);
            else if (flags & o_mofs_32) reloc(i, o_imm_32, 0);
            else if (flags & o_mofs_64) reloc(i, o_imm_64, 0);
        }

        if (insn->operand_flags[i] & o_i_rel) {
            if (operands[i].flags & o_rel_8) {
                if (insn->flags & o_imm_8) reloc(i, o_imm_8, 1);
                else if (insn->flags & o_imm_16) error("internal error: short rel with o_imm_16");
                else if (insn->flags & o_imm_32) reloc(i, o_imm_32, 1);
                else error("internal error: short rel on unknown size");
            } else {
                if (insn->flags & o_imm_8) reloc(i, o_imm_8, 1);
                else if (insn->flags & o_imm_16) reloc(i, o_imm_16, 1);
                else if (insn->flags & o_imm_32) reloc(i, o_imm_32, 1);
                else if (insn->flags & o_imm_64) emit(operands[i].offset, 8);
            }
        }
    }
}

