/* stages.c: the code generator's state at the points STAGE_POINT marks (include/stages.h),
   written as text and, for states O and A, read back in place of the function's own.

   One line is one record: its kind, its number and NAME=VALUE fields; ';' starts a comment.
   Nothing in the text is an address: blocks are numbered in list order, variables in table
   order, ops as TCC numbers them, and one record names another by its number (0 none).

   Writing only reads TCC's memory.  A byte of a record that no field covers and that is not
   0 is written as an "extra" line, so that a state never loses anything silently; the
   reader takes only those a lowered switch leaves and refuses the others.  Reading first checks the whole text, then fills the function's pools
   with STALE bytes and builds them again from the text alone, through TCC's own POOL_ALLOC.
   What still comes from the compile around it: the options, the segments, the function's own
   symbol, type and parameter list, and for each named variable its symbol, type and segment,
   which are looked up by name in the table the front end had made.

   8087 code is covered.  The stack of the 8087 is kept by the register allocator alone
   (regalloc.c), so O and A have nothing of it, and B has the allocator's spills and reloads
   as moves 4 and 5.  Two things are written only where there is floating point:
   float_args=1 in the "global" line, when RESOLVE_STACK_BALANCE has slots to fill, and a
   "const" line for each constant, with its bytes, which are in the file's literals and not
   in the function.  A start looks for them there, and adds them if they are not.

   A switch is covered at O, where it is one block and its cases.  At A it is blocks with
   compares, or a table: SWITCH_TABLE_LIST's records are "table" lines, and the block that
   jumps through one has its cases.  They are written of a function with 8087 code only; of
   another one the text still says "not_covered a switch table", as it always has.

   Not covered, and refused when read: those switch tables, inline assembler. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "codeop.h"
#include "backend.h"
#include "explain.h"
#include "native.h"
#include "stages.h"

#define STALE 0xF4
#define OP_FLAGS(op) D(fp_add(CODE_OP_INFO_TABLE_P, (u16)(op) * OPINFO_RECSIZE))
#define VARIABLES ((u16)((VARIABLE_TABLE_END - 2) / VAR_RECSIZE))
#define VAR_NUMBER(v) ((u16)(((v) - 2) / VAR_RECSIZE + 1))
#define VAR_RECORD(n) ((u16)(((n) - 1) * VAR_RECSIZE + 2))
#define POOL_USED(pool) W(fp_add((pool), 4))
#define POOL_FREE(pool) W(fp_add((pool), 6))
#define LITERAL_BYTE(offset) B(MK_FP(W(DATA_BYTE_POOL_SEG_P), (offset)))
#define SC_PARAM 6
#define LITERALS "s@"               /* the file's literals as a variable; no C names it */

int native_staging;
static void (*state_callback)(void *, const char *);
static void *state_context;
static char *start_text;            /* the state O or A to start from */
static char start_error[256];
static int start_taken;

static void set_staging(void) { native_staging = state_callback != 0 || start_text != 0; }

void tcc101_stages(void (*state)(void *, const char *), void *context)
{
    state_callback = state;
    state_context = context;
    set_staging();
}

void tcc101_start_from(const char *text)
{
    free(start_text);
    start_text = 0;
    if (text) {
        start_text = malloc(strlen(text) + 1);
        strcpy(start_text, text);
    }
    start_taken = 0;
    start_error[0] = 0;
    set_staging();
}

const char *tcc101_start_error(void)
{
    if (start_error[0])
        return start_error;
    return start_text && !start_taken ? "no function of that name was compiled" : 0;
}

/* ---- the fields ---- */
enum { NUMBER, BLOCK, VARIABLE };   /* what a field's value is: itself, or a record */
typedef struct { const char *name; u8 offset, size, type, kinds; } Field;
#define K(kind) (1 << (kind))
#define ALL 0x3F

/* the records of FLOW_BLOCK_POOL_SEG, whose fields depend on the kind.  The two links are
   the order of the lines */
static const Field BLOCK_FIELDS[] = {
    {"kind", CNODE_KIND, 2, NUMBER, ALL},
    {"refs", CNODE_JUMP_REFS, 2, NUMBER, ALL},
    {"first", CNODE_FIRST_OP, 2, NUMBER, ALL & ~K(CNK_SCOPE_ENTRY)},
    {"tree_regs", CNODE_SCOPE_REG_MASK, 2, NUMBER, K(CNK_SCOPE_ENTRY)},
    {"count", CNODE_OP_COUNT, 2, NUMBER, ALL},
    {"jump", CNODE_JUMP_KIND, 2, NUMBER, ALL},
    {"target", CNODE_TARGET, 2, BLOCK, ALL & ~K(CNK_SCOPE_ENTRY) & ~K(CNK_SCOPE_EXIT)},
    {"parent", CNODE_SCOPE_PARENT, 2, BLOCK, K(CNK_SCOPE_ENTRY)},
    {"entry", CNODE_SCOPE_ENTRY, 2, BLOCK, K(CNK_SCOPE_EXIT)},
    {"info", CNODE_SCOPE_INFO, 2, NUMBER, K(CNK_SCOPE_ENTRY)},
    {"own_regs", CNODE_SCOPE_OWN_REGS, 2, NUMBER, K(CNK_SCOPE_ENTRY)},
    {"child", CNODE_SCOPE_CHILD, 2, BLOCK, K(CNK_SCOPE_ENTRY)},
    {"sibling", CNODE_SCOPE_SIBLING, 2, BLOCK, K(CNK_SCOPE_ENTRY)},
    {"selector", CNODE_SWITCH_LOW_OP, 2, NUMBER, K(CNK_SWITCH)},
    {"selector_high", CNODE_SWITCH_HIGH_OP, 2, NUMBER, K(CNK_SWITCH)},
    {"flags", CNODE_FLAGS, 2, NUMBER, ALL},
    {"weight", CNODE_LOOP_WEIGHT, 2, NUMBER, ALL},
    {0, 0, 0, 0, 0}};

/* the records of VARIABLE_TABLE_SEG; the symbol is written as its name, and the type and the
   segment go with the symbol */
static const Field VAR_FIELDS[] = {
    {"scope", VAR_SCOPE_BLOCK, 2, BLOCK, ALL},
    {"type_kind", VAR_TYPE_KIND, 1, NUMBER, ALL},
    {"register", VAR_REGISTER, 1, NUMBER, ALL},
    {"preferred", VAR_PREFERRED_REG, 1, NUMBER, ALL},
    {"symbol_kind", VAR_SYMBOL_KIND, 1, NUMBER, ALL},
    {"flags", VAR_FLAGS, 1, NUMBER, ALL},
    {"offset", VAR_FRAME_OFFSET, 2, NUMBER, ALL},
    {"uses", VAR_USE_COUNT, 2, NUMBER, ALL},
    {"es_weight", VAR_ES_CLASS_WEIGHT, 2, NUMBER, ALL},
    {"index_weight", VAR_INDEX_WEIGHT, 2, NUMBER, ALL},
    {"shift_uses", VAR_SHIFT_COUNT_USES, 2, NUMBER, ALL},
    {"stamp", VAR_STORE_STAMP, 2, NUMBER, ALL},
    {"excluded", VAR_EXCLUDED_REGS, 2, NUMBER, ALL},
    {0, 0, 0, 0, 0}};

/* the globals that belong to the function's state; the block ones by number */
typedef struct { const char *name; u16 offset; u8 size, type; u16 mask; } Global;
static const Global GLOBALS[] = {
    {"return_label", 0x8104, 2, BLOCK, 0xFFFF},     /* FUNCTION_RETURN_LABEL */
    {"outer_scope", 0x810C, 2, BLOCK, 0xFFFF},      /* FUNCTION_OUTER_SCOPE_BLOCK */
    {"used_regs", 0x811C, 2, NUMBER, 0xFFFF},       /* CODEGEN_USED_REG_MASK */
    {"claimed_regs", 0x811E, 2, NUMBER, 0xFFFF},    /* FUNCTION_CLAIMED_REG_MASK */
    {"params_address", 0x82C4, 1, NUMBER, 4},       /* ASM_OUTPUT_FLAGS, SIMPLIFY_BLOCK_ZERO_CONSTS' bit */
    {0, 0, 0, 0, 0}};

/* what an op's operand words are */
enum { OPS, LEAF, CONSTANT, RAW };
static int operand_shape(u8 op)
{
    u32 flags = OP_FLAGS(op);
    if (flags & OPDF_LEAF)
        return LEAF;
    if (flags & 8)
        return CONSTANT;
    return (flags & OPDF_NO_OPERANDS) || op == OPC_LINE ? RAW : OPS;
}

static int has_8087_code(void)
{
    for (u16 n = 1; n < CODE_OP_NEXT_INDEX; n++)
        if (OP_FLAGS(COP_B(n * 4, COP_OPCODE)) & OPDF_FPU)
            return 1;
    return 0;
}

/* does the prologue narrow a float parameter that came as a double (EMIT_REGISTER_PARAM_MOVES)? */
static int has_narrowed_parameter(void)
{
    for (u16 v = 2; v < VARIABLE_TABLE_END; v += VAR_RECSIZE)
        if (VAR_B(v, VAR_SYMBOL_KIND) == SC_PARAM && VAR_B(v, VAR_TYPE_KIND) == TK_FLOAT && CODEGEN_PARAM_LIST == 0)
            return 1;
    return 0;
}

/* are there "table" lines?  At O the table list is still the function's before
   (LOWER_SWITCHES empties it) */
static int tables_shown(char point) { return point != 'O' && SWITCH_TABLE_LIST && has_8087_code(); }

/* why a function is outside what the text covers, or 0 */
static const char *not_covered(char point)
{
    int tables = tables_shown(point);
    if (point != 'O' && SWITCH_TABLE_LIST && !tables)
        return "a switch table";
    for (u16 block = CODE_BLOCK_LIST_HEAD; block; block = CNODE_W(block, CNODE_NEXT))
        if (CNODE_W(block, CNODE_KIND) > (point == 'O' || tables ? CNK_SWITCH : CNK_LABEL))
            return "a switch or inline assembler block";
    return 0;
}

/* the number of a table's record, in the list's order */
static u16 table_number(u16 record)
{
    u16 k = 1;
    for (u16 table = SWITCH_TABLE_LIST; table; table = CNODE_W(table, CNODE_NEXT), k++)
        if (table == record)
            return k;
    return 0;
}

/* how many bytes of the variable called name a leaf op reads as a floating constant
   (EMIT_FLOAT_CONSTANT), 0 if it is none */
static u16 constant_size(u8 op, const char *name)
{
    if (op < OPC_VAR_FLT || op > OPC_VAR_LDBL || strcmp(name, LITERALS))
        return 0;
    return op == OPC_VAR_FLT ? 4 : op == OPC_VAR_DBL ? 8 : 10;
}

/* ---- writing ---- */
static char *out;
static size_t out_size, out_capacity;

static void put(const char *format, ...) __attribute__((format(printf, 1, 2)));
static void put(const char *format, ...)
{
    for (;;) {
        va_list ap;
        va_start(ap, format);
        int n = vsnprintf(out + out_size, out_capacity - out_size, format, ap);
        va_end(ap);
        if (out_size + (size_t)n < out_capacity) {
            out_size += (size_t)n;
            return;
        }
        out_capacity = (out_capacity + (size_t)n) * 2 + 4096;
        out = realloc(out, out_capacity);
    }
}

#define MAX_BLOCKS 1500             /* FLOW_BLOCK_POOL_SEG is one segment of 2Eh byte records */
static u16 blocks[MAX_BLOCKS + 1];  /* the record of block number n */
static u16 n_blocks;

static u16 block_number(u16 record)
{
    for (u16 n = 1; record && n <= n_blocks; n++)
        if (blocks[n] == record)
            return n;
    return record ? 0xFFFF : 0;     /* FFFFh: not on the list, which the reader refuses */
}

static void number_blocks(void)
{
    n_blocks = 0;
    for (u16 block = CODE_BLOCK_LIST_HEAD; block && n_blocks < MAX_BLOCKS; block = CNODE_W(block, CNODE_NEXT))
        blocks[++n_blocks] = block;
}

static u16 field_get(farptr at_, u8 size) { return size == 1 ? B(at_) : W(at_); }

static void put_fields(const Field *f, farptr record, int kind, u8 *covered)
{
    for (; f->name; f++) {
        if (!(f->kinds & K(kind)))
            continue;
        u16 value = field_get(fp_add(record, f->offset), f->size);
        put(" %s=%u", f->name, f->type == BLOCK ? block_number(value) : value);
        memset(covered + f->offset, 1, f->size);
    }
}

static void put_extra(const char *what, u16 number, farptr record, const u8 *covered, unsigned size)
{
    for (unsigned i = 0; i < size; i++)
        if (!covered[i] && B(fp_add(record, (i16)i)))
            put("extra %s=%u byte=%u value=%u\n", what, number, i, B(fp_add(record, (i16)i)));
}

/* the symbol of table entry variable as text: its name, and ~K for the K-th entry of a name
   that other scopes use too; '-' for a temporary */
static const char *variable_name(u16 variable)
{
    static char text[128];
    u16 symbol = VAR_W(variable, VAR_SYMBOL);
    if (!symbol)
        return "-";
    unsigned earlier = 1;
    char name[96];
    strcpy(name, explain_symbol(symbol));
    for (u16 v = 2; v < variable; v += VAR_RECSIZE)
        if (VAR_W(v, VAR_SYMBOL) && !strcmp(explain_symbol(VAR_W(v, VAR_SYMBOL)), name))
            earlier++;
    if (earlier > 1)
        snprintf(text, sizeof text, "%s~%u", name, earlier);
    else
        snprintf(text, sizeof text, "%s", name);
    return text;
}

/* one line for each constant, by its place and its size */
static void put_constants(void)
{
    u16 k = 0;
    for (u16 n = 1; n < CODE_OP_NEXT_INDEX; n++) {
        u16 op = n * 4, offset = OPND_W(op, OPND_RIGHT), before = 1;
        u8 code = COP_B(op, COP_OPCODE);
        if (code < OPC_VAR_FLT || code > OPC_VAR_LDBL)
            continue;
        u16 size = constant_size(code, variable_name(OPND_W(op, OPND_LEFT)));
        while (before < n && (COP_B(before * 4, COP_OPCODE) != code || OPND_L(before * 4, 0) != OPND_L(op, 0)))
            before++;
        if (!size || before < n)
            continue;
        put("const %u offset=%u bytes=", ++k, offset);
        for (u16 i = 0; i < size; i++)
            put(i ? ":%02x" : "%02x", (u32)offset + i < DATA_BYTE_POOL_LENGTH ? LITERAL_BYTE(offset + i) : 0);
        put("\n");
    }
}

static void write_state(char point)
{
    out_size = 0;
    put("state %c version=1\n", point);
    put("function %s\n", explain_symbol(CODEGEN_FUNCTION_SYMBOL));
    if (not_covered(point))
        put("not_covered %s\n", not_covered(point));
    if (point == 'F') {
        for (u16 v = 2; v < VARIABLE_TABLE_END; v += VAR_RECSIZE)
            if (VAR_W(v, VAR_FRAME_OFFSET))
                put("slot %u bp=%d\n", VAR_NUMBER(v), (i16)VAR_W(v, VAR_FRAME_OFFSET));
        put("frame made=%u locals=%u saved=%u", (CODEGEN_FUNCTION_FLAGS & 0x100) != 0, FRAME_LOCALS_SIZE,
            CODEGEN_USED_REG_MASK & 0x300);
        put("%s%s\n", has_narrowed_parameter() ? " narrowed=1" : "", !B(OPTION_FAST_FLOAT_P) && has_8087_code() ? " fst=0" : "");
        if (tables_shown(point))        /* where each is, from the function's first byte */
            for (u16 table = SWITCH_TABLE_LIST; table; table = CNODE_W(table, CNODE_NEXT))
                put("table %u at=%u\n", table_number(table), FRAG_W(CNODE_W(table, CNODE_FRAGMENT), FRAG_START_OFFSET) -
                    FRAG_W(2, FRAG_START_OFFSET));
        put("end\n");
        state_callback(state_context, out);
        return;
    }
    number_blocks();
    int tables = tables_shown(point);
    put("global ops=%u", CODE_OP_NEXT_INDEX - 1);
    for (const Global *g = GLOBALS; g->name; g++) {
        u16 value = field_get(DSPTR(g->offset), g->size) & g->mask;
        put(" %s=%u", g->name, g->type == BLOCK ? block_number(value) : value);
    }
    put(STACK_BALANCE_NEEDED ? " float_args=1\n" : "\n");
    for (u16 n = 1; n <= n_blocks; n++) {
        farptr record = MK_FP(FLOW_BLOCK_POOL_SEG, blocks[n]);
        u16 kind = CNODE_W(blocks[n], CNODE_KIND);
        u8 covered[CNODE_RECSIZE] = {0};
        if (kind > 5)
            kind = 5;
        put("block %u", n);
        put_fields(BLOCK_FIELDS, record, kind, covered);
        if (point == 'B') {
            put(" moves=%u", CNODE_W(blocks[n], CNODE_HISTORY) / RHIST_RECSIZE + 1);
            memset(covered + CNODE_HISTORY, 1, 2);
        }
        put("\n");
        /* the links are the order, if both ways agree; no code yet: FFFFh */
        if (CNODE_W(blocks[n], CNODE_PREV) == (n > 1 ? blocks[n - 1] : 0))
            memset(covered + CNODE_PREV, 1, 2);
        memset(covered + CNODE_NEXT, 1, 2);
        if (kind == CNK_SWITCH && (point == 'O' || tables))     /* the "case" lines */
            memset(covered + CNODE_CASE_LIST, 1, 2);
        if (kind == CNK_SWITCH && tables)                       /* the "table" line with this block */
            memset(covered + CNODE_SWITCH_TABLE, 1, 2);
        if (CNODE_W(blocks[n], CNODE_FRAGMENT) == 0xFFFF)
            memset(covered + CNODE_FRAGMENT, 1, 2);
        /* NEW_SCOPE_ENTER_BLOCK links the outer scope as a child of "block 0" (flowblk.c:68):
           the word is this one of the pool's first record */
        if (blocks[n] == 2 && CNODE_W(0, CNODE_SCOPE_CHILD) == FUNCTION_OUTER_SCOPE_BLOCK)
            memset(covered + CNODE_SCOPE_CHILD - 2, 1, 2);
        put_extra("block", n, record, covered, sizeof covered);
    }
    if (n_blocks == 0 || blocks[n_blocks] != CODE_BLOCK_LIST_TAIL)
        put("extra tail\n");
    for (u16 n = 1, k = 1; n <= n_blocks && (point == 'O' || tables); n++)
        if (CNODE_W(blocks[n], CNODE_KIND) == CNK_SWITCH)
            for (u16 item = CNODE_W(blocks[n], CNODE_CASE_LIST); item; item = SWCASE_W(item, SWCASE_NEXT), k++)
                put("case %u block=%u value=%u high=%u target=%u\n", k, n, SWCASE_W(item, SWCASE_VALUE),
                    SWCASE_W(item, SWCASE_VALUE_HIGH), block_number(SWCASE_W(item, SWCASE_TARGET)));
    for (u16 table = SWITCH_TABLE_LIST; table && tables; table = CNODE_W(table, CNODE_NEXT)) {
        u16 n = 1;
        while (n < n_blocks && (CNODE_W(blocks[n], CNODE_KIND) != CNK_SWITCH ||
                                CNODE_W(blocks[n], CNODE_CASE_LIST) != CNODE_W(table, CNODE_CASE_LIST)))
            n++;
        put("table %u kind=%u flags=%u count=%u target=%u block=%u\n", table_number(table), CNODE_W(table, CNODE_KIND),
            CNODE_W(table, CNODE_FLAGS), CNODE_W(table, CNODE_CASE_COUNT), block_number(CNODE_W(table, CNODE_TARGET)), n);
    }
    for (u16 v = 2; v < VARIABLE_TABLE_END; v += VAR_RECSIZE) {
        farptr record = MK_FP(VARIABLE_TABLE_SEG, v);
        u8 covered[VAR_RECSIZE] = {0};
        put("var %u name=%s", VAR_NUMBER(v), variable_name(v));
        put_fields(VAR_FIELDS, record, 0, covered);
        put("\n");
        memset(covered + VAR_SYMBOL, 1, 2);
        if (VAR_W(v, VAR_SYMBOL)) {
            memset(covered + VAR_TYPE, 1, 2);
            memset(covered + VAR_SEGMENT, 1, 2);
        }
        put_extra("var", VAR_NUMBER(v), record, covered, sizeof covered);
    }
    put_constants();
    for (u16 n = 1; n < CODE_OP_NEXT_INDEX; n++) {
        u16 op = n * 4;
        u8 code = COP_B(op, COP_OPCODE);
        u16 left = OPND_W(op, OPND_LEFT), right = OPND_W(op, OPND_RIGHT);
        put("op %u code=%u flags=%u register=%u class=%u", n, code, COP_B(op, COP_FLAGS), COP_B(op, COP_REGISTER),
            COP_B(op, COP_REG_CLASS));
        if (code == OPC_SWITCH_TABLE && tables)
            left = table_number(left);
        switch (operand_shape(code)) {
        case LEAF: put(" var=%u offset=%u\n", VAR_NUMBER(left), right); break;
        case CONSTANT: put(" low=%u high=%u\n", left, right); break;
        case RAW: put(" word1=%u word2=%u\n", left, right); break;
        default: put(" left=%u right=%u\n", left, right); break;
        }
    }
    if (point == 'B')
        for (u16 h = 0; h < HISTORY_END_OFFSET; h += RHIST_RECSIZE) {
            u16 partner = RHIST_W(h, RHIST_PARTNER);    /* an op, or a spill's temporary */
            if (RHIST_B(h, RHIST_ACTION) == RHA_SPILL || RHIST_B(h, RHIST_ACTION) == RHA_RELOAD)
                partner = VAR_NUMBER(partner);
            put("move %u action=%u word=%u register=%u before=%d value=%u partner=%u\n", h / RHIST_RECSIZE + 1,
                RHIST_B(h, RHIST_ACTION), RHIST_B(h, RHIST_IS_WORD), RHIST_B(h, RHIST_REGISTER),
                (i16)RHIST_W(h, RHIST_INSN_INDEX), RHIST_W(h, RHIST_VALUE_OP), partner);
        }
    put("end\n");
    state_callback(state_context, out);
}

/* ---- reading ---- */
static void refuse(const char *format, ...) __attribute__((format(printf, 1, 2), noreturn));
static void refuse(const char *format, ...)
{
    va_list ap;
    va_start(ap, format);
    vsnprintf(start_error, sizeof start_error, format, ap);
    va_end(ap);
    C0_TERMINATE(255);              /* a long jump to native_run, which returns 255 */
    abort();
}

/* one line, cut into words; a field is taken once, and finish_line refuses what is left */
#define MAX_WORDS 40
static struct { char *words[MAX_WORDS]; int n, number; } line;

static int next_line(char **cursor)
{
    while (**cursor) {
        char *start = *cursor, *end = strchr(start, '\n');
        *cursor = end ? end + 1 : start + strlen(start);
        if (end)
            *end = 0;
        if (strchr(start, ';'))
            *strchr(start, ';') = 0;
        line.number++;
        line.n = 0;
        for (char *w = strtok(start, " \t\r"); w; w = strtok(0, " \t\r")) {
            if (line.n == MAX_WORDS)
                refuse("line %d: too many words", line.number);
            line.words[line.n++] = w;
        }
        if (line.n)
            return 1;
    }
    return 0;
}

static u32 to_number(const char *text, u32 limit)
{
    char *end;
    unsigned long value = strtoul(text, &end, 0);
    if (!*text || *end || *text == '-' || value > limit)
        refuse("line %d: bad number %s", line.number, text);
    return (u32)value;
}

static char *take(const char *name)
{
    size_t n = strlen(name);
    for (int i = 2; i < line.n; i++)
        if (line.words[i] && !strncmp(line.words[i], name, n) && line.words[i][n] == '=') {
            char *value = line.words[i] + n + 1;
            line.words[i] = 0;
            return value;
        }
    refuse("line %d: no %s", line.number, name);
}

/* is the field there?  For one that only some functions have */
static int has(const char *name)
{
    size_t n = strlen(name);
    for (int i = 2; i < line.n; i++)
        if (line.words[i] && !strncmp(line.words[i], name, n) && line.words[i][n] == '=')
            return 1;
    return 0;
}

static u16 take_number(const char *name, u32 limit) { return (u16)to_number(take(name), limit); }

static void finish_line(void)
{
    for (int i = 2; i < line.n; i++)
        if (line.words[i])
            refuse("line %d: %s is not a field of this record, or is there twice", line.number, line.words[i]);
}

/* the k-th line of a kind must have number k */
static void expect_number(u16 number)
{
    if (line.n < 2 || to_number(line.words[1], 0xFFFF) != number)
        refuse("line %d: %s number %u expected", line.number, line.words[0], number);
}

typedef struct { u16 field[18]; } Read;     /* a record's fields, in its table's order */
static Read *read_blocks, *read_vars;
typedef struct { u8 code, flags, reg, class; u16 left, right; } ReadOp;
static ReadOp *read_ops;
typedef struct { u16 block, value, high, target; } ReadCase;
static ReadCase *read_cases;
static u16 n_cases;
typedef struct { u16 offset, size, now; u8 bytes[10]; } ReadConstant;    /* now: where it is in this compile */
static ReadConstant *read_constants;
static u16 n_constants, read_float_args;
typedef struct { u16 kind, flags, count, target, block, record; } ReadTable;
static ReadTable *read_tables;
static u16 n_tables;
typedef struct { u16 block; u8 byte, value; } ReadExtra;
static ReadExtra *read_extras;
static u16 n_extras;
static char (*read_names)[128];
static u16 n_vars, n_ops, read_globals[8];

static int kind_of(const Read *block) { return block->field[0]; }

static u16 block_field(u16 block, const char *name)
{
    for (int i = 0; BLOCK_FIELDS[i].name; i++)
        if (!strcmp(BLOCK_FIELDS[i].name, name))
            return read_blocks[block].field[i];
    abort();
}

static void read_fields(const Field *f, Read *to, int kind)
{
    for (int i = 0; f[i].name; i++)
        to->field[i] = f[i].kinds & K(i == 0 ? 0 : kind) ? take_number(f[i].name, f[i].size == 1 ? 0xFF : 0xFFFF) : 0;
}

/* the checks that keep TCC's passes inside the records: every number names a record of the
   right kind, ops only use earlier ops, blocks do not share ops, scopes are a tree.  Whether
   some C leads to the state is not asked here */
static void check_blocks(void)
{
    if (!n_blocks || !read_globals[0] || read_globals[0] > n_blocks || read_globals[1] > n_blocks ||
        (read_globals[1] && kind_of(&read_blocks[read_globals[1]]) != CNK_SCOPE_ENTRY))
        refuse("the return label or the outer scope is no block, or not of its kind");
    u8 *owned = calloc((size_t)n_ops + 2, 1);
    for (u16 b = 1; b <= n_blocks; b++) {
        int kind = kind_of(&read_blocks[b]);
        for (int i = 0; BLOCK_FIELDS[i].name; i++)
            if (BLOCK_FIELDS[i].type == BLOCK && read_blocks[b].field[i] > n_blocks)
                refuse("block %u: %s is no block", b, BLOCK_FIELDS[i].name);
        u16 first = block_field(b, "first"), count = block_field(b, "count");
        if (count && ((kind != CNK_CODE && kind != CNK_SWITCH) || !first || (u32)first + count > (u32)n_ops + 1))
            refuse("block %u: ops %u to %u are not there for it", b, first, first + count - 1);
        for (u16 i = 0; i < count; i++)
            if (owned[first + i]++)
                refuse("op %u is in two blocks", first + i);
        if ((block_field(b, "jump") & JMP_KIND_MASK) && !block_field(b, "target"))
            refuse("block %u jumps nowhere", b);
        if ((block_field(b, "jump") & JMP_KIND_MASK) > JMP_LOOP)
            refuse("block %u: no such jump", b);
        if (kind == CNK_SWITCH && start_text[6] == 'O' && (!count || !block_field(b, "selector") || block_field(b, "selector") >= first + count ||
                                   block_field(b, "selector_high") >= first + count || block_field(b, "jump") != JMP_ALWAYS))
            refuse("block %u: a switch without its selector or its default", b);
        if (kind == CNK_SCOPE_EXIT &&
            (!block_field(b, "entry") || kind_of(&read_blocks[block_field(b, "entry")]) != CNK_SCOPE_ENTRY))
            refuse("block %u closes no scope", b);
        if (kind == CNK_SCOPE_ENTRY) {
            u16 parent = block_field(b, "parent"), child = block_field(b, "child"), sibling = block_field(b, "sibling");
            if (parent >= b || (parent && kind_of(&read_blocks[parent]) != CNK_SCOPE_ENTRY) || (!parent) != (b == read_globals[1]))
                refuse("block %u: its enclosing scope is not an earlier one", b);
            if (child && (child <= b || block_field(child, "parent") != b || kind_of(&read_blocks[child]) != CNK_SCOPE_ENTRY))
                refuse("block %u: its first inner scope is not one", b);
            if (sibling && (sibling >= b || block_field(sibling, "parent") != parent ||
                            kind_of(&read_blocks[sibling]) != CNK_SCOPE_ENTRY))
                refuse("block %u: its sibling is not an earlier scope of the same one", b);
        }
    }
    free(owned);
}

/* the constant op n reads, or 0 if it reads none */
static const ReadConstant *constant_for(u16 n)
{
    const ReadOp *o = &read_ops[n];
    u16 size = operand_shape(o->code) == LEAF ? constant_size(o->code, read_names[o->left]) : 0;
    if (!size)
        return 0;
    for (u16 k = 1; k <= n_constants; k++)
        if (read_constants[k].offset == o->right && read_constants[k].size == size)
            return &read_constants[k];
    refuse("op %u: no such constant", n);
}

/* the cases of a switch are in the order of their values, as the parser keeps them */
static void check_cases(void)
{
    for (u16 c = 1; c <= n_cases; c++) {
        const ReadCase *now = &read_cases[c], *before = &read_cases[c - 1];
        if (!now->block || now->block > n_blocks || kind_of(&read_blocks[now->block]) != CNK_SWITCH || !now->target ||
            now->target > n_blocks || (kind_of(&read_blocks[now->target]) != CNK_LABEL && start_text[6] == 'O'))
            refuse("case %u: its block is no switch, or its target no label", c);
        if (c > 1 && (now->block < before->block || (now->block == before->block &&
            (i32)((u32)now->high << 16 | now->value) <= (i32)((u32)before->high << 16 | before->value))))
            refuse("case %u is not after the one before", c);
    }
}

/* each block with a switch's jump has one table, with as many labels as it has cases */
static void check_tables(void)
{
    for (u16 b = 1; b <= n_blocks && start_text[6] == 'A'; b++) {
        u16 mine = 0, cases = 0;
        for (u16 c = 1; c <= n_cases; c++)
            cases += read_cases[c].block == b;
        for (u16 k = 1; k <= n_tables; k++)
            if (read_tables[k].block == b) {
                mine++;
                if ((read_tables[k].kind != SWT_VALUES && read_tables[k].kind != SWT_JUMPS) || !cases ||
                    read_tables[k].count != cases || read_tables[k].target > n_blocks ||
                    (!read_tables[k].target && read_tables[k].kind == SWT_JUMPS))
                    refuse("table %u is not that of the cases of block %u", k, b);
            }
        if (mine != (kind_of(&read_blocks[b]) == CNK_SWITCH) || (mine && block_field(b, "jump") != JMP_ALWAYS))
            refuse("block %u: a switch without its table or its default", b);
    }
    for (u16 k = 1; k <= n_tables; k++)
        if (!read_tables[k].block || read_tables[k].block > n_blocks || start_text[6] != 'A')
            refuse("table %u: no such block", k);
}

/* can op n be the value of an 8087 op's operand? */
static int is_real(u16 n)
{
    u8 code = read_ops[n].code;
    return n && ((OP_FLAGS(code) & OPDF_FPU) || code == OPC_JOINED_VALUE);
}

static void check_ops(void)
{
    for (u16 n = 1; n <= n_ops; n++) {
        const ReadOp *o = &read_ops[n];
        if (o->code > OPC_FABS)
            refuse("op %u: no such op", n);
        if (o->code == OPC_ARG_SLOT && !read_float_args)
            refuse("op %u: a slot for an argument, and no float_args", n);
        if (o->code == OPC_SWITCH_TABLE && (!o->left || o->left > n_tables))
            refuse("op %u: no such table", n);
        int shape = operand_shape(o->code);
        if (shape == LEAF && (!o->left || o->left > n_vars))
            refuse("op %u: no such variable", n);
        if (shape == OPS && (o->left >= n || o->right >= n))
            refuse("op %u: an operand is not an earlier op", n);
        if (((o->code >= OPC_FADD_FLT && o->code <= OPC_FDIVR_LDBL && (OP_FLAGS(o->code) & OPDF_FPU)) ||
             (o->code >= OPC_FCOMP_FLT && o->code <= OPC_FCOMP_LDBL)) && (!is_real(o->left) || !is_real(o->right)))
            refuse("op %u: an operand that is no floating value", n);
        constant_for(n);
    }
}

static void check_vars(void)
{
    for (u16 v = 1; v <= n_vars; v++) {
        u16 scope = read_vars[v].field[0];
        if (scope > n_blocks || (scope && kind_of(&read_blocks[scope]) != CNK_SCOPE_ENTRY))
            refuse("var %u: its scope is no scope", v);
        if (read_vars[v].field[1] > 0x18)
            refuse("var %u: no such type kind", v);
    }
}

/* where a state starts: O and A do, the others are only written */
static char start_point(const char *word) { return (*word == 'O' || *word == 'A') && !word[1] ? *word : 0; }

static void parse(char *text)
{
    size_t lines = 2;
    for (const char *c = text; *c; c++)
        lines += *c == '\n';
    read_blocks = calloc(lines, sizeof *read_blocks);
    read_vars = calloc(lines, sizeof *read_vars);
    read_ops = calloc(lines, sizeof *read_ops);
    read_names = calloc(lines, sizeof *read_names);
    read_cases = calloc(lines, sizeof *read_cases);
    read_constants = calloc(lines, sizeof *read_constants);
    read_extras = calloc(lines, sizeof *read_extras);
    read_tables = calloc(lines, sizeof *read_tables);
    n_tables = 0;
    n_blocks = n_vars = n_ops = n_cases = n_constants = n_extras = read_float_args = 0;
    int globals = 0, ended = 0;
    u16 ops = 0;
    line.number = 0;
    for (char *cursor = text; next_line(&cursor);) {
        const char *kind = line.words[0];
        if (ended)
            refuse("line %d: something after end", line.number);
        if (line.number == 1) {
            if (strcmp(kind, "state") || line.n != 3 || !start_point(line.words[1]) || strcmp(line.words[2], "version=1"))
                refuse("not a state O or A, version 1");
        } else if (!strcmp(kind, "function")) {
            /* its name has been looked at (wanted) */
        } else if (!strcmp(kind, "global")) {
            if (globals++)
                refuse("line %d: global twice", line.number);
            line.words[line.n++] = line.words[1];       /* no number in this line */
            ops = take_number("ops", 0x3FFE);
            for (int i = 0; GLOBALS[i].name; i++)
                read_globals[i] = take_number(GLOBALS[i].name, GLOBALS[i].mask);
            if (has("float_args"))
                read_float_args = take_number("float_args", 1);
            finish_line();
        } else if (!strcmp(kind, "block")) {
            if (n_blocks == MAX_BLOCKS - 1)
                refuse("too many blocks");
            expect_number(++n_blocks);
            char *value = take("kind");
            u16 block_kind = (u16)to_number(value, CNK_SWITCH);
            char again[24];
            snprintf(again, sizeof again, "kind=%u", block_kind);
            line.words[line.n++] = again;
            read_fields(BLOCK_FIELDS, &read_blocks[n_blocks], block_kind);
            finish_line();
        } else if (!strcmp(kind, "extra")) {
            /* LOWER_SWITCH makes a code block of a switch and leaves its words there
               (switch.c:81): CNODE_CASE_LIST and the two selectors.  Nothing reads them */
            line.words[line.n++] = line.words[1];
            ReadExtra *e = &read_extras[n_extras++];
            e->block = take_number("block", 0xFFFF);
            e->byte = (u8)take_number("byte", CNODE_RECSIZE - 1);
            e->value = (u8)take_number("value", 0xFF);
            finish_line();
            u8 word = e->byte & 0xFE;
            if (e->block != n_blocks || kind_of(&read_blocks[n_blocks]) != CNK_CODE ||
                (word != CNODE_CASE_LIST && word != CNODE_SWITCH_LOW_OP && word != CNODE_SWITCH_HIGH_OP))
                refuse("line %d: byte %u of block %u is not one a switch leaves", line.number, e->byte, e->block);
        } else if (!strcmp(kind, "case")) {
            expect_number(++n_cases);
            ReadCase *c = &read_cases[n_cases];
            c->block = take_number("block", 0xFFFF);
            c->value = take_number("value", 0xFFFF);
            c->high = take_number("high", 0xFFFF);
            c->target = take_number("target", 0xFFFF);
            finish_line();
        } else if (!strcmp(kind, "table")) {
            expect_number(++n_tables);
            ReadTable *k = &read_tables[n_tables];
            k->kind = take_number("kind", SWT_JUMPS);
            k->flags = take_number("flags", 0xFFFF);
            k->count = take_number("count", 0x7FFF);
            k->target = take_number("target", 0xFFFF);
            k->block = take_number("block", 0xFFFF);
            finish_line();
        } else if (!strcmp(kind, "var")) {
            if (n_vars == 2184)
                refuse("too many variables");
            expect_number(++n_vars);
            snprintf(read_names[n_vars], sizeof *read_names, "%s", take("name"));
            read_fields(VAR_FIELDS, &read_vars[n_vars], 0);
            finish_line();
        } else if (!strcmp(kind, "const")) {
            expect_number(++n_constants);
            ReadConstant *c = &read_constants[n_constants];
            c->offset = c->now = take_number("offset", 0xFFFF);
            for (char *byte = take("bytes"), *end = ":"; *end; byte = end + 1) {
                unsigned long value = strtoul(byte, &end, 16);
                if (end != byte + 2 || (*end && *end != ':') || c->size == sizeof c->bytes)
                    refuse("line %d: these are not the bytes of a constant", line.number);
                c->bytes[c->size++] = (u8)value;
            }
            if (c->size != 4 && c->size != 8 && c->size != 10)
                refuse("line %d: a constant of %u bytes", line.number, c->size);
            finish_line();
        } else if (!strcmp(kind, "op")) {
            if (n_ops == 0x3FFE)
                refuse("too many ops");
            expect_number(++n_ops);
            ReadOp *o = &read_ops[n_ops];
            o->code = (u8)take_number("code", 0xFF);
            o->flags = (u8)take_number("flags", 0xFF);
            o->reg = (u8)take_number("register", 0xFF);
            o->class = (u8)take_number("class", 0xFF);
            static const char *const names[4][2] = {{"left", "right"}, {"var", "offset"}, {"low", "high"}, {"word1", "word2"}};
            int shape = operand_shape(o->code);
            o->left = take_number(names[shape][0], 0xFFFF);
            o->right = take_number(names[shape][1], 0xFFFF);
            finish_line();
        } else if (!strcmp(kind, "end"))
            ended = 1;
        else
            refuse("line %d: %s is not read", line.number, kind);
    }
    if (!ended || !globals || ops != n_ops)
        refuse("the state is cut short");
    check_blocks();
    check_cases();
    check_tables();
    check_ops();
    check_vars();
}

/* the function a state names: the word after "function" */
static int wanted(const char *text)
{
    char name[128];
    const char *at_ = strstr(text, "\nfunction ");
    return !at_ || sscanf(at_, "\nfunction %127s", name) != 1 ||
           !strcmp(name, explain_symbol(CODEGEN_FUNCTION_SYMBOL));
}

static void stale(farptr pool, u16 from)
{
    u16 capacity = W(fp_add(pool, 2));
    if (W(pool) && capacity > from)
        memset(at(MK_FP(W(pool), from)), STALE, capacity - from);
    POOL_USED(pool) = from;
    POOL_FREE(pool) = 0;
}

static u16 new_record(farptr pool, u16 size)
{
    u16 record = POOL_ALLOC(pool, size);
    memset(at(MK_FP(W(pool), record)), 0, size);
    return record;
}

static void write_fields(const Field *f, farptr record, const Read *from, int kind)
{
    for (int i = 0; f[i].name; i++) {
        if (!(f[i].kinds & K(kind)))
            continue;
        u16 value = f[i].type == BLOCK ? blocks[from->field[i]] : from->field[i];
        if (f[i].size == 1)
            B(fp_add(record, f[i].offset)) = (u8)value;
        else
            W(fp_add(record, f[i].offset)) = value;
    }
}

/* the constants of the text, in the file's literals: where the text says if these are its
   bytes, as when the source is the same, and if not as EMIT_FLOAT_CONSTANT puts one */
static void place_constants(void)
{
    for (u16 k = 1; k <= n_constants; k++) {
        ReadConstant *c = &read_constants[k];
        u16 i = 0;
        while (i < c->size && (u32)c->offset + i < DATA_BYTE_POOL_LENGTH && LITERAL_BYTE(c->offset + i) == c->bytes[i])
            i++;
        if (i == c->size)
            continue;
        if (B(BCC_PACK_FLAG_P) && (BYTE_POOL_LENGTH() & 1))
            EMIT_VALUE(0);
        u16 offset = BYTE_POOL_LENGTH();
        for (i = 0; i < c->size; i++)
            EMIT_VALUE((i8)c->bytes[i]);
        c->now = MERGE_DUPLICATE_BYTES(offset);
    }
}

static void read_state(char point)
{
    for (u16 block = CODE_BLOCK_LIST_HEAD; block; block = CNODE_W(block, CNODE_NEXT))
        if (CNODE_W(block, CNODE_KIND) > CNK_SWITCH)
            refuse("the function has an inline assembler block");
    char *text = malloc(strlen(start_text) + 1);
    strcpy(text, start_text);
    parse(text);

    /* the symbols the front end knows, by name */
    typedef struct { char name[128]; u16 symbol, type, segment; } Known;
    u16 n_known = VARIABLES;
    Known *known = calloc((size_t)n_known + 1, sizeof *known);
    for (u16 k = 0; k < n_known; k++) {
        u16 v = VAR_RECORD(k + 1);
        strcpy(known[k].name, variable_name(v));
        known[k].symbol = VAR_W(v, VAR_SYMBOL);
        known[k].type = VAR_W(v, VAR_TYPE);
        known[k].segment = VAR_W(v, VAR_SEGMENT);
        if (known[k].symbol)
            CALL_FAR(SET_SYMBOL_VARIABLE_HOOK, A16(known[k].symbol), A16(0));
    }

    /* nothing of the function's own state is left behind */
    stale(FLOW_BLOCK_POOL_SEG_P, 2);
    stale(VARIABLE_TABLE_SEG_P, 2);
    stale(CODE_OP_POOL_SEG_P, 4);
    stale(CODE_OPERAND_POOL_SEG_P, 4);
    stale(CASE_ENTRY_POOL_SEG_P, 2);
    stale(REG_HISTORY_POOL_SEG_P, 0);
    stale(LIVE_VALUE_POOL_SEG_P, 0);

    /* the return label is the function's first record (INIT_FUNCTION_STATE), the others in
       list order */
    blocks[0] = 0;
    blocks[read_globals[0]] = new_record(FLOW_BLOCK_POOL_SEG_P, CNODE_RECSIZE);
    for (u16 b = 1; b <= n_blocks; b++)
        if (b != read_globals[0])
            blocks[b] = new_record(FLOW_BLOCK_POOL_SEG_P, CNODE_RECSIZE);
    for (u16 b = 1; b <= n_blocks; b++) {
        write_fields(BLOCK_FIELDS, MK_FP(FLOW_BLOCK_POOL_SEG, blocks[b]), &read_blocks[b], kind_of(&read_blocks[b]));
        CNODE_W(blocks[b], CNODE_NEXT) = b < n_blocks ? blocks[b + 1] : 0;
        CNODE_W(blocks[b], CNODE_PREV) = blocks[b - 1];
        CNODE_W(blocks[b], CNODE_FRAGMENT) = 0xFFFF;
    }
    for (u16 e = 0; e < n_extras; e++)
        B(MK_FP(FLOW_BLOCK_POOL_SEG, blocks[read_extras[e].block] + read_extras[e].byte)) = read_extras[e].value;
    for (u16 c = 1, last = 0; c <= n_cases; c++) {
        u16 item = new_record(CASE_ENTRY_POOL_SEG_P, SWCASE_RECSIZE);
        SWCASE_W(item, SWCASE_VALUE) = read_cases[c].value;
        SWCASE_W(item, SWCASE_VALUE_HIGH) = read_cases[c].high;
        SWCASE_W(item, SWCASE_TARGET) = blocks[read_cases[c].target];
        if (c > 1 && read_cases[c - 1].block == read_cases[c].block)
            SWCASE_W(last, SWCASE_NEXT) = item;
        else
            CNODE_W(blocks[read_cases[c].block], CNODE_CASE_LIST) = item;
        last = item;
    }
    if (point == 'A')
        SWITCH_TABLE_LIST = 0;
    for (u16 k = 1, last = 0; k <= n_tables; k++) {
        ReadTable *from = &read_tables[k];
        u16 table = from->record = new_record(FLOW_BLOCK_POOL_SEG_P, CNODE_RECSIZE), block = blocks[from->block];
        CNODE_W(table, CNODE_FRAGMENT) = 0xFFFF;
        CNODE_W(table, CNODE_KIND) = from->kind;
        CNODE_W(table, CNODE_FLAGS) = from->flags;
        CNODE_W(table, CNODE_CASE_COUNT) = from->count;
        CNODE_W(table, CNODE_TARGET) = blocks[from->target];
        CNODE_W(table, CNODE_CASE_LIST) = CNODE_W(block, CNODE_CASE_LIST);
        if (from->kind == SWT_JUMPS)
            CNODE_W(block, CNODE_SWITCH_TABLE) = table;
        if (last)
            CNODE_W(last, CNODE_NEXT) = table;
        else
            SWITCH_TABLE_LIST = table;
        last = table;
    }
    CNODE_W(0, CNODE_SCOPE_CHILD) = blocks[read_globals[1]];    /* as NEW_SCOPE_ENTER_BLOCK leaves it */
    CODE_BLOCK_LIST_HEAD = blocks[1];
    CODE_BLOCK_LIST_TAIL = blocks[n_blocks];
    for (int i = 0; GLOBALS[i].name; i++) {
        farptr g = DSPTR(GLOBALS[i].offset);
        u16 value = GLOBALS[i].type == BLOCK ? blocks[read_globals[i]] : read_globals[i];
        if (GLOBALS[i].size == 1)
            B(g) = (u8)((B(g) & ~GLOBALS[i].mask) | value);
        else
            W(g) = value;
    }
    for (u16 n = 1; n <= n_vars; n++) {
        u16 v = new_record(VARIABLE_TABLE_SEG_P, VAR_RECSIZE);
        write_fields(VAR_FIELDS, MK_FP(VARIABLE_TABLE_SEG, v), &read_vars[n], 0);
        if (!strcmp(read_names[n], "-"))
            continue;
        u16 k = 0;
        while (k < n_known && (!known[k].symbol || strcmp(known[k].name, read_names[n])))
            k++;
        if (k == n_known)
            refuse("var %u: the compile knows no variable %s, or it is there twice", n, read_names[n]);
        VAR_W(v, VAR_SYMBOL) = known[k].symbol;
        VAR_W(v, VAR_TYPE) = known[k].type;
        VAR_W(v, VAR_SEGMENT) = known[k].segment;
        CALL_FAR(SET_SYMBOL_VARIABLE_HOOK, A16(known[k].symbol), A16(v));
        known[k].symbol = 0;
    }
    place_constants();
    STACK_BALANCE_NEEDED = (u8)read_float_args;
    for (u16 n = 1; n <= n_ops; n++) {
        const ReadOp *o = &read_ops[n];
        const ReadConstant *constant = constant_for(n);
        u16 op = new_record(CODE_OP_POOL_SEG_P, COP_RECSIZE);
        new_record(CODE_OPERAND_POOL_SEG_P, OPND_RECSIZE);
        COP_B(op, COP_OPCODE) = o->code;
        COP_B(op, COP_FLAGS) = o->flags;
        COP_B(op, COP_REGISTER) = o->reg;
        COP_B(op, COP_REG_CLASS) = o->class;
        OPND_W(op, OPND_LEFT) = operand_shape(o->code) == LEAF ? VAR_RECORD(o->left) :
            o->code == OPC_SWITCH_TABLE ? read_tables[o->left].record : o->left;
        OPND_W(op, OPND_RIGHT) = constant ? constant->now : o->right;
    }
    CODE_OP_NEXT_INDEX = n_ops + 1;
    free(known);
    free(text);
    free(read_blocks);
    free(read_vars);
    free(read_ops);
    free(read_cases);
    free(read_constants);
    free(read_extras);
    free(read_tables);
    free(read_names);
    start_taken = 1;
}

void native_stage(char point)
{
    /* a text that is no state is refused at A, by parse */
    if (start_text && point == (strncmp(start_text, "state O ", 8) ? 'A' : 'O') && wanted(start_text))
        read_state(point);
    if (state_callback)
        write_state(point);
}
