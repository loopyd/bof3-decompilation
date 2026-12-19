#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, bound at 0x1F800044 by this target's map
 * row g_battle_work. The original re-materialises the cell before every store
 * group because a store through the loaded pointer may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Action-slot pool whose 0x78-byte stride these accesses scale by. The original
 * reaches each field as `lui $at,%hi(ADDR)` + `addu $at,$at,index*0x78` +
 * `sb|sw %lo(ADDR)($at)` rather than through one shared record base, so every
 * addressed field keeps its own flat symbol: the state byte at +0x01, the byte
 * at +0x08 and the pointer word at +0x74 of one entry. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared main-executable slot allocator, outside this payload, already bound by
 * the generated undefined_funcs_auto.txt under this row name; the sibling
 * overlays name the same address claimFreeActionSlot. It returns the index of
 * the entry it claimed, which this body truncates to a byte and scales by
 * 0x78. Both claims of this body pass the same (1, 0x60) request. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C */

/* Shared main-executable handlers called once each before the body seeds the
 * work object: 0x800AFD9C and 0x800AF764 are the same pair the exact sibling
 * setupActionSlotPool and the stateSeedWorkMotion family call with no
 * arguments, and both are bound by the generated undefined_funcs_auto.txt. */
extern void func_800AFD9C(void); /* @source 0x800AFD9C */
extern void updateBattleWorkPass(void); /* @source 0x800AF764 */

/* @source 0x801EEC70
 * @behavior Work-byte-1 handler of this overlay, entry one of the three-word
 *           code pointer table at 0x801EEC04 whose first word holds this
 *           function address, so the overlays top-level dispatcher
 *           dispatchWorkStep selects it while work object byte 1 is zero. It
 *           calls func_800AFD9C and updateBattleWorkPass with no arguments, then
 *           clears work byte 0xB, seeds work byte 9 with 16 and increments work
 *           byte 1 through the pointer cell at 0x1F800044. It claims two action
 *           slots with (1, 0x60), truncating each returned index to a byte and
 *           scaling it by the 0x78-byte slot stride: the first entry receives
 *           state byte 1, tint byte 16 at +0x08 and the scratchpad work pointer
 *           at its +0x74 word, the second state byte 0 with the same tint byte
 *           and pointer, and each claim is followed by an increment of work byte
 *           0xB. It then rewrites two halfword spans with the high bit set: 256
 *           halfwords from the span at 0x80036C00 into 0x8003AC00 and 16
 *           halfwords from 0x80033C00 into 0x80037C00, each as `src | 0x8000`.
 *           Finally it raises the flag byte at 0x80145988 to 1 and republishes
 *           the first halfword of each source span at the head of its
 *           destination span. Takes no arguments, returns nothing and reads or
 *           writes no other state. The 0x18-byte frame keeps $ra at 0x14 and
 *           $s0 at 0x10 across the calls. The slot claim, 0x78 stride and pair
 *           of halfword spans follow the exact sibling stateResetSlotsTables of
 *           the same slot family, whose body carries one claim, this pair of
 *           spans and the same flag byte at 0x80145988, and the exact sibling
 *           setupActionSlotPool, which claims its slots the same way.
 * @status exact
 * @match 100.00
 * @residual none
 */
void initWorkSlotTables(void) {
  u8 *work;
  u8 *published;
  u8 *queued;
  u8 *published2;
  u8 *queued2;
  u16 *source;
  u16 *target;
  u16 *source2;
  u16 *target2;
  u32 slot;
  u32 slotOffset;
  s32 count;

  func_800AFD9C();
  updateBattleWorkPass();
  work = g_battle_work;
  work[0xB] = 0;
  work = g_battle_work;
  work[9] = 16;
  g_battle_work[1]++;

  slot = (u8)func_801E590C(1u, 0x60u);
  slotOffset = slot * 0x78;
  published = g_battle_work;
  D_801EC331[slotOffset] = 1;
  D_801EC339[slotOffset] = 16;
  queued = g_battle_work;
  *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
  queued[0xB]++;

  slot = (u8)func_801E590C(1u, 0x60u);
  slotOffset = slot * 0x78;
  published2 = g_battle_work;
  D_801EC331[slotOffset] = 0;
  D_801EC339[slotOffset] = 16;
  queued2 = g_battle_work;
  *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published2;
  queued2[0xB]++;

  count = 0;
  target = (u16 *)0x8003AC00;
  source = (u16 *)0x80036C00;
  do {
    *target++ = *source++ | 0x8000;
    count++;
  } while (count < 0x100);
  count = 0;
  target2 = (u16 *)0x80037C00;
  source2 = (u16 *)0x80033C00;
  do {
    *target2++ = *source2++ | 0x8000;
    count++;
  } while (count < 0x10);
  *(u16 *)0x8003AC00 = *(u16 *)0x80036C00;
  *(u16 *)0x80037C00 = *(u16 *)0x80033C00;
  *(u8 *)0x80145988 = 1;
}
