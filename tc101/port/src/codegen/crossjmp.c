/* crossjmp.c: from tc101/tcc/src/codegen/CROSSJMP.C (overlay ovr168): the cross-jumping pass,
   run after register allocation when optimising.  When several code blocks continue at the
   same place (by falling through or by an unconditional jump) and end with the same
   instructions, those instructions are kept once: one block keeps them in a new block of its
   own and the others are cut short and jump to it.  Each flow block's CNODE_PRED_LIST heads a
   list, linked through CNODE_PRED_NEXT, of the code blocks that reach it this way.  Two ops
   are equal when opcode, COP_FLAGS, register and operands match; because registers are already
   assigned, the register history entries attached to the ops must match too.  Table flags: 1
   variable leaf, 8 constant, 20h raw operand word.  The pass repeats while CROSS_JUMP_CHANGED
   says a block was emptied.

   Carried from bc20/port/src/codegen/crossjmp.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): CROSS_JUMP_PASS (the source the same but for names and constants); the
   file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#define OPTION_OPTIMIZE_SPEED B(OPTION_OPTIMIZE_SPEED_P)

/* where code block node really continues, skipping scope blocks and empty blocks and
   following empty jump blocks; *jumps is cleared when it is reached by a jump */
static u16 continuation(u16 target, u8 *falls)
{
    while (CNODE_W(target, CNODE_NEXT) != 0) {
        u16 kind = CNODE_W(target, CNODE_KIND);
        if (kind == 1 || kind == 2) {
            target = CNODE_W(target, CNODE_NEXT);
            continue;
        }
        if (kind != 0 || CNODE_W(target, CNODE_OP_COUNT) != 0)
            break;
        if (CNODE_W(target, CNODE_JUMP_KIND) == 0) {
            target = CNODE_W(target, CNODE_NEXT);
            continue;
        }
        if (CNODE_W(target, CNODE_JUMP_KIND) == 1) {
            target = CNODE_W(target, CNODE_TARGET);
            *falls = 0;
        }
        break;
    }
    return target;
}

/* runs the cross-jumping over the current function's block list until nothing changes */
void CROSS_JUMP_PASS(void)
{
    do {
        if (CTRL_BREAK_SEEN != 0)
            LINE_HOOK();
        CROSS_JUMP_CHANGED = 0;
        for (u16 node = CODE_BLOCK_LIST_HEAD; node != 0; node = CNODE_W(node, CNODE_NEXT))
            CNODE_W(node, CNODE_PRED_LIST) = 0;
        /* first walk: each non-empty code block that falls through or jumps unconditionally
           goes on the predecessor list of the block where it continues: a falling-through
           block at the head, jumping blocks after the head */
        for (u16 node = CODE_BLOCK_LIST_HEAD; node != 0; node = CNODE_W(node, CNODE_NEXT)) {
            if (CNODE_W(node, CNODE_KIND) != 0 || CNODE_W(node, CNODE_OP_COUNT) == 0)
                continue;
            u16 target;
            u8 falls;
            if (CNODE_W(node, CNODE_JUMP_KIND) == 1) {
                target = CNODE_W(node, CNODE_TARGET);
                falls = 0;
            } else {
                if (CNODE_W(node, CNODE_JUMP_KIND) != 0)
                    continue;
                target = CNODE_W(node, CNODE_NEXT);
                falls = 1;
                if (target == 0)
                    continue;
            }
            target = continuation(target, &falls);
            if (falls == 0) {
                CNODE_W(node, CNODE_JUMP_KIND) = 1;
                CNODE_W(node, CNODE_TARGET) = target;
            }
            if (falls != 0 || CNODE_W(target, CNODE_PRED_LIST) == 0) {
                CNODE_W(node, CNODE_PRED_NEXT) = CNODE_W(target, CNODE_PRED_LIST);
                CNODE_W(target, CNODE_PRED_LIST) = node;
            } else {
                u16 head = CNODE_W(target, CNODE_PRED_LIST);
                CNODE_W(node, CNODE_PRED_NEXT) = CNODE_W(head, CNODE_PRED_NEXT);
                CNODE_W(head, CNODE_PRED_NEXT) = node;
            }
        }
        /* second walk: each predecessor in list order (candidate) is compared with every
           predecessor after it, splitting off common tails; once a tail has been split off,
           each later predecessor compared with the new tail block is unlinked.  When
           optimising for speed the walk stops at a predecessor that jumps */
        for (u16 node = CODE_BLOCK_LIST_HEAD; node != 0; node = CNODE_W(node, CNODE_NEXT)) {
            for (u16 head = CNODE_W(node, CNODE_PRED_LIST); head != 0; head = CNODE_W(head, CNODE_PRED_NEXT)) {
                if (OPTION_OPTIMIZE_SPEED != 0 && CNODE_W(head, CNODE_JUMP_KIND) != 0)
                    break;
                u16 candidate = head, previous = head;
                for (u16 other = CNODE_W(head, CNODE_PRED_NEXT); other != 0;) {
                    candidate = SPLIT_COMMON_TAIL(other, candidate);
                    if (candidate != head) {
                        other = CNODE_W(other, CNODE_PRED_NEXT);
                        CNODE_W(previous, CNODE_PRED_NEXT) = other;
                    } else {
                        previous = other;
                        other = CNODE_W(other, CNODE_PRED_NEXT);
                    }
                }
            }
        }
    } while (CROSS_JUMP_CHANGED != 0);
}
