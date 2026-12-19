#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044. This target's map binds no
 * name there, so the cell is declared at its address-anchored name. Every
 * access group below re-reads the cell because a store through the loaded
 * pointer may alias it, and the original re-materialises it with its own
 * lui/lw pair: the leading work-byte clear, the published pointer kept across
 * the three slot stores, the claim counter and the final helper argument. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* Flat action-slot fields of the shared 0x78-byte-stride store based at
 * 0x801EC330 in main-executable RAM, reached with the scaled allocator answer
 * added to each address: slot byte 0x01, byte 0x09, byte 0x0B and word 0x74.
 * All four are bound by this target's generated undefined-syms table. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 actionSlotSelectorTable[]; /* @source 0x801EC33B @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared main-RAM flag byte written as one through its own lui/sb pair, outside
 * this overlay image. Nothing in this payload reads it back, so its role stays
 * unestablished and the name keeps the address anchor. */
extern u8 paletteStageSerialState; /* @source 0x80145988 @kind data */

/* Shared battle target byte read once, with one lbu, for the final helper
 * call. */
extern u8 D_80146384; /* @source 0x80146384 @kind data */

/* Shared action-slot allocator of the main executable at 0x801E590C, outside
 * this overlay image, called once per slot with request class 1 and code 0x6C;
 * the zero-extended low byte of the answer is the claimed slot, scaled by the
 * 0x78-byte record stride. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C @kind function */

/* Shared main-executable helper at 0x8015D71C, called once with selector 0x100
 * and no answer used, so only its effect is established and the role stays
 * address-anchored. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C @kind function */

/* Shared main-executable helper at 0x800A9610, called with the shared battle
 * target byte and flag 0x10; no answer is used. */
extern void raiseBattlerStatusFlag(u8 arg0, s32 arg1); /* @source 0x800A9610 @kind function */

/* @source 0x801EEC70
 * @behavior Work byte 1 state 0 of this overlay: entry 0 of the three-word
 *           code pointer run at 0x801EEC04 (0x801EEC70, 0x801EEDB0,
 *           0x801EEDE4) that dispatchWorkStep at 0x801EEC10 copies into its
 *           0x28-byte frame and calls through work object byte 0x01, so no jal
 *           word in the payload names this span. It clears the work object's
 *           byte 0x0B through the scratchpad pointer cell 0x1F800044, re-reads
 *           that cell and increments the object's byte 0x01 so the dispatcher
 *           moves to entry 1, then
 *           claims three action slots: every iteration calls the shared
 *           allocator at 0x801E590C with class 1 and mode 0x6C, truncates the
 *           answer to its low byte and scales it by the 0x78-byte slot stride
 *           as (slot << 4) - slot shifted left three. With that stride it
 *           clears slot byte 0x01 at 0x801EC331, stores the loop ordinal into
 *           slot byte 0x0B at 0x801EC33B, stores (ordinal * 4) + 1 into slot
 *           byte 0x09 at 0x801EC339 after reading the pointer cell, publishes
 *           that work pointer into slot word 0x74 at 0x801EC3A4 over a second
 *           cell read, and counts the claim in work byte 0x0B. It then copies
 *           entries 1 through 15 of the shared halfword row at 0x80036C00
 *           offset 0x40 into the row at 0x8003AC00 offset 0x40 with bit 0x8000
 *           set, clears the halfword at 0x8003AC40, stores 1 into the shared
 *           flag byte 0x80145988, and calls the shared helper at 0x8015D71C
 *           with 0x100 and the shared helper at 0x800A9610 with the shared
 *           battle target byte 0x80146384 and 0x10. Takes no arguments, returns
 *           nothing and reads or writes no other state; the 0x18-byte frame
 *           keeps $ra at 0x14 and $s0 at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateInitActionSlots(void) {
  u8 index;
  u8 slot;
  u8 *published;
  u8 *record;
  u32 slotOffset;
  u16 *source;
  u16 *target;

  D_1F800044[0xB] = 0;
  D_1F800044[1]++;
  for (index = 0; index < 3; index++) {
    slot = (u8)func_801E590C(1u, 0x6Cu);
    slotOffset = slot << 4;
    slotOffset -= slot;
    slotOffset <<= 3;
    published = D_1F800044;
    D_801EC331[slotOffset] = 0;
    actionSlotSelectorTable[slotOffset] = index;
    D_801EC339[slotOffset] = (index * 4) + 1;
    record = D_1F800044;
    *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
    record[0xB]++;
  }
  index = 1;
  target = (u16 *)0x8003AC00;
  source = (u16 *)0x80036C00;
  for (; index < 0x10; index++) {
    target[index + 0x20] = source[index + 0x20] | 0x8000;
  }
  PSX_PTR(u16, 0x8003AC40u)[0] = 0;
  paletteStageSerialState = 1;
  requestResourceSelector(0x100);
  raiseBattlerStatusFlag(D_80146384, 0x10);
}
