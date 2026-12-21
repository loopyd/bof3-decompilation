#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, bound at 0x1F800044 by this target's map
 * row g_battle_work. The original re-materialises the cell before every store
 * group because a store through the loaded pointer may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer in main RAM, outside this overlay image and
 * already bound by this target's generated undefined_syms_auto.txt. The body
 * publishes that pointer into the action-slot entry it claims and increments the
 * shared record byte 0xB through a second load of the same cell. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Action-slot pool whose 0x78-byte stride these accesses scale by. The original
 * reaches each field as `lui $at,%hi(ADDR)` + `addu $at,$at,index*0x78` +
 * `sb|sw %lo(ADDR)($at)` rather than through one shared record base, so both
 * addressed fields keep their own flat symbol: the state byte at +0x01 and the
 * pointer word at +0x74 of one entry. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared main-executable slot allocator, outside this payload, already bound by
 * the generated undefined_funcs_auto.txt under this row name; the sibling
 * overlays name the same address claimFreeActionSlot. It returns the index of
 * the entry it claimed, which this body truncates to a byte and scales by
 * 0x78. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C */

/* Shared main-executable effect resource helper, reached with resource 0x102. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EF324
 * @behavior Per-frame work-handler step of this overlay, entry four of the
 *           three-word code pointer run at 0x801EEC04 whose word at 0x801EEC10
 *           holds this function address. It reads the scratchpad work object
 *           through the pointer cell at 0x1F800044 and decrements its unsigned
 *           byte 9 in place (lbu / addiu -1 / sb / andi 0xFF / bnez), so the
 *           rest of the body runs only when that countdown reaches zero. On zero
 *           it calls requestResourceSelector(0x102), claims one action slot with (1,
 *           0x60), truncates the returned index to a byte, scales it by the
 *           0x78-byte slot stride and writes state byte 3 into the entry's +0x01
 *           and the shared record pointer into its +0x74 word, then increments
 *           the shared record byte 0xB; the published pointer and the incremented
 *           record are two loads of the same cell (the published and record
 *           locals), the pair the exact sibling decrementQueueSlotPointer takes.
 *           It re-reads the cell to raise bit 0x20 of
 *           work byte 0, re-reads it to set the mode byte 0x5C to 1, re-reads it
 *           before each of the three tint channels it seeds with 0x40 (0x5D,
 *           0x5E and 0x5F), re-reads it to seed the byte 9 countdown with 0xC and
 *           re-reads it once more to advance work byte 2 by one, which moves the
 *           dispatcher to the next byte-2 step. Takes no arguments, returns
 *           nothing and reads or writes no other state. The 0x18-byte frame
 *           keeps only $ra at 0x10. The slot-claim, 0x78-stride and tint-seed
 *           idiom follows the exact siblings setupActionSlotPool and
 *           decrementClearTintTriplet of this same overlay family.
 * @status exact
 * @match 100.00
 * @residual none
 */
void claimSlotSeedTint(void) {
  u8 *work;
  u8 *published;
  u8 *record;
  u32 slotOffset;
  u8 slot;

  work = g_battle_work;
  if (--work[9] == 0) {
    requestResourceSelector(0x102);
    slot = (u8)func_801E590C(1u, 0x60u);
    slotOffset = slot << 4;
    slotOffset -= slot;
    slotOffset <<= 3;
    published = battleCurrentLocalWork;
    D_801EC331[slotOffset] = 3;
    record = battleCurrentLocalWork;
    *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
    record[0xB]++;
    g_battle_work[0] |= 0x20;
    g_battle_work[0x5C] = 1;
    g_battle_work[0x5D] = 0x40;
    g_battle_work[0x5E] = 0x40;
    g_battle_work[0x5F] = 0x40;
    g_battle_work[9] = 0xC;
    g_battle_work[2]++;
  }
}
