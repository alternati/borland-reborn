/* namepool.c: from tc101/tcc/src/types/NAMEPOOL.C (overlay ovr101): the identifier table.
   Every identifier, keyword and macro name becomes one name record (BCC_SYMBOL_CREATE), so
   two spellings of a name give the same record number.  NAME_HASH_TABLE holds 1024 chain
   heads; the records live at the same offset in two 6-byte pools allocated in lockstep:
   HASH_CHAIN_LINK_SEG (+0 chain link, +2 macro definition, +4 token value) and NAME_POOL_SEG
   (+0 head of the symbols of the name, +2 offset of the text, +4 near pointer to its
   C31_BANKS entry).  The text goes to banks, pools of 64K that are never crossed.

   Stage 10c part 9 writes both functions from 1.01's source (carry.tsv: absent), bc20/port's
   C read beside it.  1.01: plain C with STRING_LENGTH, STRING_COPY and COMPARE_NAME (2.0:
   inline assembly); COPY_NAME_TO_BANK is public and takes only the text; the hash is taken
   over the length without the NUL. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "fields.h"

/* a bank entry is a struct Pool: segment, step, unit, used */
#define BANK(i) (FP_OFF(C31_BANKS_P) + 8 * (i))        /* near pointer to bank entry i */
#define BANK_SEGMENT(b) W(DSPTR(b))
#define BANK_STEP(b) W(DSPTR((b) + 2))
#define BANK_UNIT(b) W(DSPTR((b) + 4))
#define BANK_USED(b) W(DSPTR((b) + 6))
#define HASH_HEAD(h) NAME_HASH_TABLE_AT(h)

/* copies the text with its NUL into the current bank and returns bank:offset, the bank as
   the near pointer to its entry.  When the bank is nearly full (unit + length from FF00h)
   a new one is opened; as in TCC.EXE the index goes up four times on the way (twice before
   step and unit are set, once before used is cleared, once more before POOL_INIT), so the
   fields set are those of three different entries (2.0 advances it once) */
farptr COPY_NAME_TO_BANK(farptr text)
{
    u16 length = STRING_LENGTH(text) + 1;
    if ((u16)(BANK_UNIT(BANK(CURRENT_BANK_INDEX)) + length) >= 0xFF00) {
        CURRENT_BANK_INDEX += 2;
        BANK_STEP(BANK(CURRENT_BANK_INDEX)) = 1;
        BANK_UNIT(BANK(CURRENT_BANK_INDEX)) = 1;
        CURRENT_BANK_INDEX++;
        BANK_USED(BANK(CURRENT_BANK_INDEX)) = 0;
        CURRENT_BANK_INDEX++;
        POOL_INIT(DSPTR(BANK(CURRENT_BANK_INDEX)), 1);
    }
    u16 bank = BANK(CURRENT_BANK_INDEX);
    u16 offset = POOL_ALLOC(DSPTR(bank), length);
    STRING_COPY(MK_FP(BANK_SEGMENT(bank), offset), text);
    return MK_FP(bank, offset);
}

/* a new name record: the two pools allocated in lockstep, the first offset kept */
static u16 new_name(void)
{
    u16 node = POOL_ALLOC(NAME_POOL_SEG_P, NAME_RECSIZE);
    POOL_ALLOC(HASH_CHAIN_LINK_SEG_P, HLINK_RECSIZE);
    return node;
}

/* the record for the name text, created with value if it is new.  The hash, for two or
   more characters, mixes the length (without the NUL), the first two bytes and the last two
   characters; for one character (or none) it is the first byte, sign-extended and not
   masked, as in the original */
u16 BCC_SYMBOL_CREATE(farptr text, u16 value)
{
    i16 hash = (i16)STRING_LENGTH(text);
    if (hash > 1)
        hash = (i16)(((u16)(hash << 6) + W(text) + (u16)(W(fp_add(text, hash - 2)) << 3)) & 0x3FF);
    else
        hash = SB(text);
    u16 node;
    if (HASH_HEAD(hash) == 0) {
        node = new_name();
        HASH_HEAD(hash) = node;
    } else {
        /* the chain; the compare includes the NUL */
        node = HASH_HEAD(hash);
        for (;;) {
            if (COMPARE_NAME(MK_FP(W(DSPTR(NAME_W(node, NAME_TEXT_BANK))), NAME_W(node, NAME_TEXT_OFFSET)), text) == 0)
                return node;
            if (HLINK_W(node, HLINK_NEXT) == 0)
                break;
            node = HLINK_W(node, HLINK_NEXT);
        }
        u16 created = new_name();
        HLINK_W(node, HLINK_NEXT) = created;
        node = created;
    }
    HLINK_W(node, HLINK_NEXT) = 0;
    NAME_W(node, NAME_SYMBOLS) = 0;
    HLINK_W(node, HLINK_MACRO) = 0;
    HLINK_W(node, HLINK_TOKEN) = value;
    farptr where = COPY_NAME_TO_BANK(text);
    D(MK_FP(NAME_POOL_SEG, node + NAME_TEXT_OFFSET)) = where;
    return node;
}
