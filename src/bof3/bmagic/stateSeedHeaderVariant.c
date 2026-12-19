#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, bound by this target's map row
 * g_battle_work at 0x1F800044. The original re-reads the cell once per store
 * group after a store through the previously loaded pointer, because such a
 * store may alias the cell itself. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle record pointer cell at 0x8014638C in main RAM, outside this
 * overlay image. The body copies its words 0x34, 0x38 and 0x3C into the work
 * object and re-reads the cell before each copy, because a store through the
 * work pointer may alias the cell, so the pointer cell is declared volatile.
 * Bound through this target's generated undefined-syms map. */
extern u8 *volatile battleSourceRecordState; /* @source 0x8014638C @kind data */

/* Overlay-local byte table at 0x801EFE34 in the payload's trailing data block,
 * indexed without scaling by work byte 4; its selected value seeds work byte
 * 9. */
extern u8 D_801EFE34[]; /* @source 0x801EFE34 @kind table */

/* Shared main-executable resource request helper at 0x8014D6B8, invoked with
 * the literal zero; its result is discarded. */
extern void selectActiveWorkSequence(u32 arg0); /* @source 0x8014D6B8 @kind function */

/* @source 0x801EFBEC
 * @behavior Work-byte-1 handler of this overlay, entry index 3 of the
 *           five-entry code pointer table at 0x801EFE58 (0x801EF910,
 *           0x801EFAF4, 0x801EFBA8, this address, 0x801EFD84) that
 *           callWorkStepTable indexes with scratchpad work-object byte 1, so no
 *           jal in this payload names it. It copies words 0x34, 0x38 and 0x3C
 *           from the record published at 0x8014638C into the scratchpad work
 *           object read through the pointer cell 0x1F800044, adds 0x800000 to
 *           the copied 0x3C word, seeds work byte 0x25 with 0x1D and byte 0x26
 *           with zero, then branches on work byte 3: a non-zero byte stores
 *           0x1A, 1 and 0 into bytes 0x27, 0x28 and 0x24, while zero stores
 *           0xA0, 0 and 4 there. It then clears bytes 0x5D, 0x5E, 0x5F, 0x5C
 *           and 0x2A, stores 4 into byte 0x29, zero into the halfword at 0x2C
 *           and 1 into byte 0x2B, invokes the resource request helper
 *           0x8014D6B8 with zero, re-reads the work pointer, copies overlay
 *           byte table entry 0x801EFE34[work byte 4] into work byte 9 and
 *           advances work byte 2 by one at byte width. It takes no arguments,
 *           returns nothing, and the 0x18-byte frame only keeps $ra at 0x10.
 *           Work fields and helper roles remain offset- and
 *           address-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedHeaderVariant(void) {
  u8 *work;
  u8 *next;
  u8 *guard;
  u8 *tintR;
  u8 *tintG;
  u8 *tintB;
  u8 *mode;
  u8 *tail;
  u8 *index;
  u8 *pair;
  u8 *tableWork;
  u8 *step;
  u32 word3C;

  work = g_battle_work;
  *(u32 *)(work + 0x34) = *(u32 *)(battleSourceRecordState + 0x34);
  *(u32 *)(work + 0x38) = *(u32 *)(battleSourceRecordState + 0x38);
  word3C = *(u32 *)(battleSourceRecordState + 0x3C);
  work[0x25] = 0x1D;
  next = g_battle_work;
  *(u32 *)(work + 0x3C) = word3C + 0x800000u;
  next[0x26] = 0;
  guard = g_battle_work;
  if (guard[3] != 0) {
    guard[0x27] = 0x1A;
    g_battle_work[0x28] = 1;
    g_battle_work[0x24] = 0;
  } else {
    guard[0x27] = 0xA0;
    g_battle_work[0x28] = 0;
    g_battle_work[0x24] = 4;
  }
  tintR = g_battle_work;
  tintR[0x5D] = 0;
  tintG = g_battle_work;
  tintG[0x5E] = 0;
  tintB = g_battle_work;
  tintB[0x5F] = 0;
  mode = g_battle_work;
  mode[0x5C] = 0;
  tail = g_battle_work;
  tail[0x2A] = 0;
  index = g_battle_work;
  index[0x29] = 4;
  pair = g_battle_work;
  *(u16 *)(pair + 0x2C) = 0;
  pair[0x2B] = 1;
  selectActiveWorkSequence(0);
  tableWork = g_battle_work;
  tableWork[9] = D_801EFE34[tableWork[4]];
  step = g_battle_work;
  step[2]++;
}
