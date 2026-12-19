#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The original re-reads the cell after each store group
 * that writes through the loaded pointer because a store through the loaded
 * pointer may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle record pointer cell at 0x8014638C in main RAM, outside this
 * overlay image and bound by this target's generated undefined-syms map. The
 * body copies the words at 0x34, 0x38 and 0x3C of the record it points to. */
extern u8 *battleSourceRecordState; /* @source 0x8014638C @kind unknown */

/* Action-slot pool in main executable RAM whose 0x78-byte stride the claimed
 * slot index scales: the state byte at +0x01, the tint byte at +0x09 and the
 * pointer word at +0x74. The original reaches each field as a flat symbol plus
 * the scaled offset. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared main-RAM flag byte raised to 1 after the halfword span rewrite. */
extern u8 paletteStageSerialState; /* @source 0x80145988 @kind data */

/* Shared battle target byte read once for the final helper call. */
extern u8 D_80146384; /* @source 0x80146384 @kind data */

/* Shared main-executable slot allocator: claims one entry with class 1 and
 * mode 0x58 and returns its index, which this body truncates to a byte. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C @kind function */

/* Shared main-executable helper called with the battle target byte and
 * 0x10; no answer is used. */
extern void raiseBattlerStatusFlag(u8 arg0, s32 arg1); /* @source 0x800A9610 @kind function */

/* Shared main-executable helper invoked with selector 0x100 at the tail. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C @kind function */

/* @source 0x801EEC5C
 * @behavior Initial work setup handler selected by the overlay dispatcher at
 *           0x801EEC04 while work-object byte 1 is zero. It copies the words
 *           at 0x34, 0x38 and 0x3C of the battle record pointed to by the main
 *           RAM cell 0x8014638C into the scratchpad work object pointed to by
 *           the cell at 0x1F800044, holds the word at 0x3C in a local so its
 *           load precedes the work byte 0xB clear and its store follows it,
 *           re-reads the work cell before the store and the byte 0x1 advance,
 *           clears work byte 0xB and advances work byte 1 by one so the
 *           dispatcher moves to its next handler. It claims one action slot
 *           through func_801E590C with class 1 and mode 0x58, truncates the
 *           returned index to a byte and scales it by the 0x78-byte slot
 *           stride as (slot << 4) - slot shifted left three, then stamps slot
 *           state byte 0, tint byte 8 and the scratchpad work pointer in the
 *           entry word at +0x74 while incrementing work byte 0xB through its
 *           own cell read. It then rewrites 256 halfwords from 0x80036C00 into
 *           0x8003AC00 with bit 0x8000 set, raises the shared main-RAM flag
 *           byte at 0x80145988 to 1, calls raiseBattlerStatusFlag with the shared battle
 *           target byte 0x80146384 and 0x10, and calls requestResourceSelector with
 *           selector 0x100. Takes no arguments, returns nothing, and its
 *           0x18-byte frame keeps only $ra at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateInitWorkTable(void) {
  u8 *source;
  u8 *work;
  u8 *next;
  u32 value;
  u8 slot;
  u32 slotOffset;
  u8 *published;
  u8 *queued;
  u16 *tableTarget;
  u16 *tableSource;
  u16 count;

  source = battleSourceRecordState;
  work = g_battle_work;
  *(u32 *)(work + 0x34) = *(u32 *)(source + 0x34);
  *(u32 *)(work + 0x38) = *(u32 *)(source + 0x38);
  value = *(u32 *)(source + 0x3C);
  work[0xB] = 0;
  next = g_battle_work;
  *(u32 *)(work + 0x3C) = value;
  next[1]++;
  slot = (u8)func_801E590C(1u, 0x58u);
  count = 0;
  tableTarget = (u16 *)0x8003AC00;
  slotOffset = slot << 4;
  slotOffset -= slot;
  slotOffset <<= 3;
  published = g_battle_work;
  D_801EC331[slotOffset] = 0;
  D_801EC339[slotOffset] = 8;
  queued = g_battle_work;
  *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
  queued[0xB]++;
  tableSource = (u16 *)0x80036C00;
  for (; count < 0x100; count++) {
    tableTarget[count] = tableSource[count] | 0x8000;
  }
  paletteStageSerialState = 1;
  raiseBattlerStatusFlag(D_80146384, 0x10);
  requestResourceSelector(0x100);
}
