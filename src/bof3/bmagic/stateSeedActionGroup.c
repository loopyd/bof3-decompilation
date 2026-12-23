#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, declared the way this
 * target's exact sibling
 * decrementCopyTripletDirection
 * declares it: a store through the loaded pointer may alias the cell, so the
 * cell is re-read wherever the original re-materialises it with its own
 * `lui 0x1F80` plus `lw 0x44` pair, and one local holds the pointer for a group
 * of stores that share it. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle record pointer in main RAM at 0x801EB4E0, outside this overlay
 * image and bound by this target's generated undefined_syms_auto.txt. Byte 8
 * and words 0x34, 0x38 and 0x3C are copied into the work object. Its role is
 * not proven here, so the name stays address-anchored, as in the exact sibling
 * above. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Action-slot pool at 0x801EC330 in main RAM: 0x78-byte stride. The original
 * reaches each field through its own flat symbol - `lui $at,%hi(SYM)`,
 * `addu $at,$at,slot*0x78`, store `%lo(SYM)($at)` - with the scaled index in
 * one register shared by every store, so each addressed field keeps its own
 * address-anchored name: the state byte at +0x01, the byte at +0x04, the bytes
 * at +0x09 and +0x0B and the work-pointer word at +0x74. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC334[]; /* @source 0x801EC334 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 actionSlotSelectorTable[]; /* @source 0x801EC33B @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared main-executable action-slot allocator, outside this overlay image and
 * bound by this target's generated undefined_funcs_auto.txt. Both calls pass
 * class 1 and mode 0x51 and truncate the returned index to a byte. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C */

/* Shared main-executable effect resource helper, outside this overlay image
 * and bound by this target's generated undefined_funcs_auto.txt; the body
 * reaches it with resource 0x100. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EEC5C
 * @behavior Work byte 1 state 0 of this overlay: entry 0 of the two-word code
 *           pointer pair that the dispatcher at 0x801EEC04 copies into its own
 *           frame and calls through the scratchpad work object's byte 1, so no
 *           jal in the payload names this body. It first copies byte 8 of the
 *           shared battle record reached through the pointer cell at
 *           0x801EB4E0 into the work object's byte 8; the record and work cells
 *           are then re-read for the position copy below, because the byte
 *           store may alias them. The body copies record words 0x34, 0x38 and
 *           0x3C into the same offsets of the work object through one cell
 *           read held in a register across the three word stores, clears work
 *           byte 0xB and increments work byte 1 through its own cell read,
 *           advancing the dispatcher to its second handler.
 *           It then claims one action slot of the 0x78-byte pool at 0x801EC330
 *           through claimFreeActionSlot(1, 0x51), truncates the answer to a
 *           byte, scales it with the shift chain sll 4, subu, sll 3, takes
 *           another cell read for the published work pointer, clears that
 *           slot's state byte 0x801EC331 to 0, loads the work cell again into
 *           the count pointer and publishes the work pointer into slot word
 *           0x801EC3A4; the count pointer's byte 0xB is then incremented.
 *           A do/while loop runs eight more times with the same claim call: each
 *           slot takes state 1 at 0x801EC331, the first claimed index at
 *           0x801EC334, the one-based ordinal at 0x801EC339, the zero-based
 *           ordinal at 0x801EC33B, the reloaded work pointer at slot word
 *           0x801EC3A4 and one more increment of work byte 0xB, the claim count.
 *           It ends by calling requestResourceSelector(0x100). Takes no arguments and
 *           returns nothing through the jr $ra at 0x801EEDD0; the 0x20-byte
 *           frame keeps $ra at 0x1C and $s0 to $s2 at 0x10 to 0x18. The roles
 *           of the work bytes, of the slot bytes and of the allocator mode 0x51
 *           are not established beyond what this body does to them, so they
 *           stay offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedActionGroup(void) {
  u8 *firstPublished;
  u8 *work;
  u32 lastWord;
  u8 *stateWork;
  u8 *countWork;
  u32 first;
  u32 slot;
  u32 offset;
  u32 i;

  g_battle_work[8] = battleCurrentLocalWork[8];
  work = g_battle_work;
  *(u32 *)(work + 0x34) = *(u32 *)(battleCurrentLocalWork + 0x34);
  *(u32 *)(work + 0x38) = *(u32 *)(battleCurrentLocalWork + 0x38);
  lastWord = *(u32 *)(battleCurrentLocalWork + 0x3C);
  work[0xB] = 0;
  stateWork = g_battle_work;
  *(u32 *)(work + 0x3C) = lastWord;
  stateWork[1]++;
  first = func_801E590C(1u, 0x51u) & 0xFFu;
  offset = first << 4;
  offset -= first;
  offset <<= 3;
  firstPublished = g_battle_work;
  D_801EC331[offset] = 0;
  countWork = g_battle_work;
  *(u32 *)&actionSlotPointerTable[offset] = (u32)firstPublished;
  countWork[0xB]++;
  i = 0;
  do {
    u8 *loopCountWork;
    u8 *published;
    u32 slotOffset;

    slot = func_801E590C(1u, 0x51u) & 0xFFu;
    slotOffset = slot << 4;
    slotOffset -= slot;
    slotOffset <<= 3;
    published = g_battle_work;
    D_801EC331[slotOffset] = 1;
    D_801EC334[slotOffset] = first;
    D_801EC339[slotOffset] = i + 1;
    actionSlotSelectorTable[slotOffset] = i;
    loopCountWork = g_battle_work;
    *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
    loopCountWork[0xB]++;
    i++;
  } while (i < 8);
  requestResourceSelector(0x100);
}
