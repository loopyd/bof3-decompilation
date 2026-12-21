#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The original re-reads the cell after each store group
 * that writes through the loaded pointer. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer cell in main RAM at 0x801EB4E0, outside
 * this overlay image and already bound by the generated undefined-syms map. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Action-slot pool in main executable RAM whose 0x78-byte stride the claimed
 * slot index scales: the state byte at +0x01, the tint byte at +0x09 and the
 * word at +0x74 that receives the scratchpad work pointer. The original
 * reaches each field as a flat symbol plus the scaled offset. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Per-slot flag table in the overlay image at 0x801EF790, cleared to zero
 * here and stamped -1 by the nearby-slot scanner. */
extern s8 D_801EF790[]; /* @source 0x801EF790 @kind data */

/* Shared main-RAM flag byte raised to 1 after the halfword span rewrite. */
extern u8 paletteStageSerialState; /* @source 0x80145988 @kind data */

/* Shared main-executable slot allocator: claims one entry with class 1 and the
 * passed mode and returns its index, which this body truncates to a byte. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C */

/* Shared main-executable helper invoked with selector 0x100 at the tail. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EEC5C
 * @behavior Initial work setup handler selected by the overlay dispatcher at
 *           0x801EEC04 while work-object byte 1 is zero. It clears all eight
 *           bytes of the overlay flag table at 0x801EF790, copies shared
 *           record byte 0x08 into work byte 0x08 through the pointer cell at
 *           0x1F800044, then re-reads the record and work pointers to copy
 *           record words 0x34, 0x38 and 0x3C into the work object, clears work
 *           byte 0xB and advances work byte 1 so the dispatcher moves on. It
 *           claims one action slot through 0x801E590C with class 1 and mode
 *           0x67, truncates the returned index to a byte, scales it by the
 *           0x78-byte slot stride and stamps slot state byte 0, tint byte 1 and
 *           the scratchpad work pointer in the entry's +0x74 word while
 *           incrementing work byte 0xB through its own cell read. It then
 *           rewrites 256 halfwords from 0x80036C00 into 0x8003AC00 with bit
 *           0x8000 set, raises the shared flag byte at 0x80145988 to 1 and
 *           calls requestResourceSelector with selector 0x100. Takes no arguments and
 *           returns nothing; the 0x18-byte frame keeps only $ra at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateInitWorkSlots(void) {
  u32 *record;
  u32 *work;
  u8 *published;
  u8 *queued;
  u16 *source;
  u16 *target;
  u32 slot;
  u32 slotOffset;
  u16 count;

  count = 0;
  do {
    D_801EF790[count] = 0;
    count++;
  } while (count < 8);

  g_battle_work[8] = battleCurrentLocalWork[8];
  work = (u32 *)g_battle_work;
  record = (u32 *)battleCurrentLocalWork;
  work[0xD] = record[0xD];
  work[0xE] = record[0xE];
  work[0xF] = record[0xF];
  ((u8 *)work)[0xB] = 0;
  g_battle_work[1]++;

  slot = (u8)func_801E590C(1u, 0x67u);
  count = 0;
  target = (u16 *)0x8003AC00;
  slotOffset = slot << 4;
  slotOffset -= slot;
  slotOffset <<= 3;
  published = g_battle_work;
  D_801EC331[slotOffset] = 0;
  D_801EC339[slotOffset] = 1;
  queued = g_battle_work;
  *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
  queued[0xB]++;
  source = (u16 *)0x80036C00;
  for (; count < 0x100; count++) {
    target[count] = source[count] | 0x8000;
  }
  paletteStageSerialState = 1;
  requestResourceSelector(0x100);
}
