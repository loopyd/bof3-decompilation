#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, bound at 0x1F800044 by this target's map
 * row g_battle_work. The original re-materialises the cell before every later
 * store group because a store through the loaded pointer may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer in main RAM, outside this overlay image and
 * already bound by this target's generated undefined_syms_auto.txt. Words 0x34,
 * 0x38 and 0x3C are the record's published position triplet, which the same
 * record pointer supplies to every sibling of this handler family. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Shared main-executable resource helper, reached with resource 0 for the
 * effect's default frame resource. The address is outside this payload and this
 * target's generated undefined_funcs_auto.txt already binds it. */
extern void selectActiveWorkSequence(s32 arg0); /* @source 0x8014D6B8 */

/* @source 0x801EEFC8
 * @behavior Per-frame work-handler step of this overlay, entry two of the
 *           three-word code pointer run at 0x801EEC04 whose word at 0x801EEC08
 *           holds this function address, so the overlays work-byte-1 dispatcher
 *           selects it. It reads the scratchpad work object through the pointer
 *           cell at 0x1F800044 and decrements its unsigned byte 9 in place
 *           (lbu / addiu -1 / sb / andi 0xFF / bnez), so the rest of the body
 *           runs only when that countdown reaches zero. On zero it seeds the
 *           work words 0x14 and 0x20 with 0x07800000 and 0x600000, copies the
 *           shared record position words 0x34 and 0x38, then takes record word
 *           0x3C, writes work byte 0x25 to 0x1D and publishes that record word
 *           plus the work word 0x14 into work word 0x3C. It then writes work
 *           byte 0x26 to 0, 0x27 to 0x1A, 0x28 to 1, 0x48 to 2 and both words
 *           0x40 and 0x44 to 0x10000 from one loaded pointer, and clears the
 *           tint bytes 0x5D, 0x5E, 0x5F and 0x5C with a fresh read of the cell
 *           per store. It writes 0x2A to 0 and 0x29 to 4, then from one more
 *           read the byte 0x2B to 1 and the halfword 0x2C to 0, and from a last
 *           read the byte 0x24 to 0. The byte 0x24 store fills the delay slot of
 *           the call selectActiveWorkSequence(0), after which the body re-reads the cell,
 *           seeds work byte 9 with 0x10 and advances work byte 2 by one, which
 *           moves the dispatcher to the next byte-2 step. Takes no arguments,
 *           returns nothing and reads or writes no other state. The 0x18-byte
 *           frame keeps only $ra at 0x10. The same seed family, the per-store
 *           cell locals and the store order of the zero-cleared channels follow
 *           the exact sibling decrementSeedHeader, which writes the same work
 *           bytes with that overlay's own constants.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSetupWorkTransform(void) {
  u8 *work;
  u8 *record;
  u8 *next;
  u8 *tilt;
  u8 *kind;
  u8 *mode;
  u8 *clear;
  u8 *reduce;
  u8 *dim;
  u8 *dark;
  u8 *flag;
  u8 *index;
  u8 *pair;
  u8 *step;
  s32 tail;

  if (--g_battle_work[9] == 0) {
    work = g_battle_work;
    record = battleCurrentLocalWork;
    *(s32 *)(work + 0x14) = 0x07800000;
    *(s32 *)(work + 0x20) = 0x600000;
    *(s32 *)(work + 0x34) = *(s32 *)(record + 0x34);
    *(s32 *)(work + 0x38) = *(s32 *)(record + 0x38);
    tail = *(s32 *)(record + 0x3C);
    work[0x25] = 0x1D;
    next = g_battle_work;
    *(s32 *)(work + 0x3C) = tail + *(s32 *)(work + 0x14);
    next[0x26] = 0;
    tilt = g_battle_work;
    tilt[0x27] = 0x1A;
    kind = g_battle_work;
    kind[0x28] = 1;
    mode = g_battle_work;
    mode[0x48] = 2;
    clear = g_battle_work;
    *(s32 *)(mode + 0x40) = 0x10000;
    *(s32 *)(mode + 0x44) = 0x10000;
    clear[0x5D] = 0;
    reduce = g_battle_work;
    reduce[0x5E] = 0;
    dim = g_battle_work;
    dim[0x5F] = 0;
    dark = g_battle_work;
    dark[0x5C] = 0;
    flag = g_battle_work;
    flag[0x2A] = 0;
    index = g_battle_work;
    index[0x29] = 4;
    pair = g_battle_work;
    pair[0x2B] = 1;
    step = g_battle_work;
    *(u16 *)(pair + 0x2C) = 0;
    step[0x24] = 0;
    selectActiveWorkSequence(0);
    g_battle_work[9] = 0x10;
    g_battle_work[2]++;
  }
}
