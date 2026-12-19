#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The body re-reads the cell with its own lui/lw pair
 * before each store group because a store through the loaded pointer may alias
 * the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle record pointer cell at 0x8014638C in main RAM, outside this
 * payload. The body copies the words at 0x34, 0x38 and 0x3C of the record it
 * points at into the scratchpad work object. */
extern u8 *battleSourceRecordState; /* @source 0x8014638C @kind unknown */

/* Action-slot pool at 0x801EC330 in main RAM, whose 0x78-byte stride these
 * accesses scale by. The original reaches each addressed field through its own
 * flat symbol with a shared scaled index, and this target's generated
 * undefined-symbol table already binds every address. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 D_801EC33A[]; /* @source 0x801EC33A @kind data */
extern u8 actionSlotSelectorTable[]; /* @source 0x801EC33B @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */
extern u8 slotTargetXTable[]; /* @source 0x801EC364 @kind data */
extern u8 D_801EC368[]; /* @source 0x801EC368 @kind data */
extern u8 D_801EC36E[]; /* @source 0x801EC36E @kind data */

/* Shared action-slot allocator and helper of the main executable. The
 * allocator returns the claimed slot index zero-extended, truncated to a byte
 * here without a failure test; the helper receives selector 0x100. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C @kind function */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C @kind function */

/* @source 0x801EEC94
 * @behavior Entry 0 of the six-word work byte 1 handler run at 0x801EEC04
 *           (0x801EEC94, 0x801EEE44, 0x801EEEE0, 0x801EEFF0, 0x801EF024,
 *           0x801EF168), which the entry dispatcher at 0x801EEC1C copies into
 *           its 0x30-byte frame and invokes with the scratchpad work object's
 *           unsigned byte 1 scaled by four, so no jal in this payload names
 *           this address. It copies the words at 0x34, 0x38 and 0x3C of the
 *           shared battle record pointer cell at 0x8014638C into the scratchpad
 *           work object at 0x1F800044, then claims two 0x78-byte action slots
 *           through func_801E590C(1, 0x1D), truncating each returned index to a
 *           byte and never testing the pool-full code. The first slot receives
 *           byte 0 at pool offsets 0x01 and 0x09 and 0x0A, the work pointer at
 *           word 0x74, and the work object's words 0x34 and 0x38 and halfword
 *           0x3E at pool offsets 0x34, 0x38 and 0x3E. The second slot receives
 *           byte 1 at 0x01, byte 0x30 at 0x0B, byte 0 at 0x09 and 0x0A, the
 *           work pointer at 0x74, and the same work words and halfword at 0x34,
 *           0x38 and 0x3E. It then calls requestResourceSelector(0x100), clears work
 *           bytes 0xB and 9 through fresh reads of the pointer cell and
 *           increments work byte 1 through a third read. Takes no arguments,
 *           returns nothing and keeps a 0x18-byte frame holding $ra at 0x10.
 *           The slot fields, claim mode and helper selectors stay anchored to
 *           their literals and addresses.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initWorkActionSlots(void) {
  u8 *record;
  u8 *work;

  record = battleSourceRecordState;
  work = g_battle_work;
  *(u32 *)(work + 0x34) = *(u32 *)(record + 0x34);
  *(u32 *)(work + 0x38) = *(u32 *)(record + 0x38);
  *(u32 *)(work + 0x3C) = *(u32 *)(record + 0x3C);
  {
    u32 firstOffset;
    u8 *firstSlotWork;
    u8 *firstWork;

    firstOffset = (u8)func_801E590C(1, 0x1D) * 0x78;
    firstSlotWork = g_battle_work;
    D_801EC331[firstOffset] = 0;
    D_801EC339[firstOffset] = 0;
    D_801EC33A[firstOffset] = 0;
    firstWork = g_battle_work;
    *(u8 **)&actionSlotPointerTable[firstOffset] = firstSlotWork;
    *(u32 *)&slotTargetXTable[firstOffset] = *(u32 *)(firstWork + 0x34);
    *(u32 *)&D_801EC368[firstOffset] = *(u32 *)(firstWork + 0x38);
    *(u16 *)&D_801EC36E[firstOffset] = *(u16 *)(firstWork + 0x3E);
  }
  {
    u32 secondOffset;
    u8 *secondSlotWork;
    u8 *secondWork;

    secondOffset = (u8)func_801E590C(1, 0x1D) * 0x78;
    secondSlotWork = g_battle_work;
    D_801EC331[secondOffset] = 1;
    actionSlotSelectorTable[secondOffset] = 0x30;
    D_801EC339[secondOffset] = 0;
    D_801EC33A[secondOffset] = 0;
    secondWork = g_battle_work;
    *(u8 **)&actionSlotPointerTable[secondOffset] = secondSlotWork;
    *(u32 *)&slotTargetXTable[secondOffset] = *(u32 *)(secondWork + 0x34);
    *(u32 *)&D_801EC368[secondOffset] = *(u32 *)(secondWork + 0x38);
    *(u16 *)&D_801EC36E[secondOffset] = *(u16 *)(secondWork + 0x3E);
  }
  requestResourceSelector(0x100);
  g_battle_work[0xB] = 0;
  g_battle_work[9] = 0;
  g_battle_work[1]++;
}
