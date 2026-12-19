#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work as the other exact lifts of this overlay declare it. The
 * original re-reads the cell for the published pointer, for the byte 0xB
 * increment and for the byte 1 advance, because a store through the pointer it
 * supplied may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Action-slot pool at 0x801EC330 in main-executable RAM, outside this overlay's
 * image, whose 0x78-byte stride the claimed slot index scales. The original
 * reaches each stamped field as `lui $at,%hi(ADDR)` + `addu $at,$at,offset` +
 * `sb %lo(ADDR)($at)`, so every stamped field keeps its own flat symbol. The
 * roles of the stamped bytes are not established here, so they stay
 * address-anchored. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC332[]; /* @source 0x801EC332 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */

/* Pointer word 0x74 of the same 0x78-byte slot, where this body publishes the
 * scratchpad work-object pointer. */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared main-executable slot allocator at 0x801E590C: claims one entry with
 * class 1 and the passed mode and returns its index, which this body truncates
 * to a byte. Sibling overlays name the same address claimFreeActionSlot, but
 * this target's map binds no row for it, so the prototype stays
 * address-anchored and relies on the generated raw func row. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C */

/* Shared main-executable helper invoked with selector 0x100 at the tail. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EEC5C
 * @behavior Work byte 1 state 0 handler of this overlay: entry 0 of the two-word
 *           code pointer pair that the dispatcher at 0x801EEC04 copies into
 *           its own frame and calls through the scratchpad work object's byte
 *           1, so no jal in the payload names this body. It clears work byte
 *           0xB to zero, then loops four times: claims one 0x78-byte action slot
 *           of the pool at 0x801EC330 through func_801E590C(1, 0x2B), truncates
 *           the answer to a byte and scales it with the shift chain sll 4, subu,
 *           sll 3, stamps slot byte 0x801EC331 with the loop ordinal, clears
 *           slot byte 0x801EC332 and stamps slot byte 0x801EC339 with 0x10. It
 *           reads the scratchpad work pointer cell 0x1F800044 once for the
 *           published pointer and again for the increment, publishes the first
 *           sample into slot word 0x801EC3A4 and increments work byte 0xB
 *           through the second. After the loop it calls requestResourceSelector(0x100)
 *           and increments work byte 1 through a fresh cell read, advancing the
 *           dispatcher to the entry-1 handler forwardBattleIdleFlag. Takes no
 *           arguments and returns nothing; the 0x20-byte frame keeps $ra at
 *           0x18 and $s0/$s1 at 0x10/0x14 for the loop ordinal and the hoisted
 *           0x10 stamp. The slot-claim and 0x78-stride idiom follows the exact
 *           siblings stateInitWorkSlots and stateSeedSlotBatch of the same slot
 *           family; no byte-identical twin exists in the payloads, so the clone
 *           lever was declined and the siblings supplied shape evidence only.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedOrdinalSlots(void) {
  u8 index;
  u8 slot;
  u32 slotOffset;
  u8 *published;
  u8 *queued;

  g_battle_work[0xB] = 0;
  for (index = 0; index < 4; index++) {
    slot = (u8)func_801E590C(1u, 0x2Bu);
    slotOffset = slot << 4;
    slotOffset -= slot;
    slotOffset <<= 3;
    published = g_battle_work;
    D_801EC331[slotOffset] = index;
    D_801EC332[slotOffset] = 0;
    D_801EC339[slotOffset] = 0x10;
    queued = g_battle_work;
    *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
    queued[0xB]++;
  }
  requestResourceSelector(0x100);
  g_battle_work[1]++;
}
