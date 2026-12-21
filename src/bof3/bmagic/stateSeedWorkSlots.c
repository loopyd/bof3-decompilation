#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The original reads the cell once for the copied
 * record byte 0x08, again for the record word triplet, again for the work step
 * byte 0x01, twice per claimed slot and once at the tail, so every read below
 * is its own load of the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer cell at 0x801EB4E0 in main RAM, outside
 * this overlay image and bound by the generated undefined-syms map. The body
 * copies its byte 0x08 and its word triplet 0x34, 0x38 and 0x3C into the work
 * object. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Action-slot pool in main executable RAM whose stride the claimed slot index
 * scales to 0x78 bytes: the state byte at +0x01, the ordinal byte at +0x04 and
 * the word at +0x74 that receives the scratchpad work pointer. The original
 * reaches each field as a flat symbol plus the scaled offset. */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC334[]; /* @source 0x801EC334 @kind data */
extern u8 actionSlotPointerTable[]; /* @source 0x801EC3A4 @kind data */

/* Shared main-RAM flag byte raised to 1 after the halfword span rewrite. */
extern u8 paletteStageSerialState; /* @source 0x80145988 @kind data */

/* Shared main-executable slot allocator: claims one entry with class 1 and the
 * passed size and returns its index, which this body truncates to a byte. The
 * same-target lift renderPointHeadingHit claims its slot with the same class
 * and size pair. */
extern u32 claimFreeActionSlot(u32 arg0, u32 arg1); /* @source 0x801E590C */

/* Shared main-executable helper invoked with selector 0x100 at the tail. */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C */

/* @source 0x801EEC5C
 * @behavior First handler of the two-entry dispatch run that dispatchWorkState
 *           at 0x801EEC04 installs on its own frame, words 0x801EEC5C and
 *           0x801EED90, and selects with work-object byte 0x1; it takes no
 *           arguments and returns nothing.
 *           It copies byte 0x08 of the shared record that 0x801EB4E0 points to
 *           into work byte 0x08, copies the record words 0x34, 0x38 and 0x3C
 *           into the same work words, clears work byte 0x0B and advances work
 *           byte 0x01 by one so the dispatcher moves on.
 *           It then claims two action slots through the shared allocator at
 *           0x801E590C with class 1 and size 0x18, truncating each returned
 *           index to a byte and scaling it by the 0x78-byte slot stride; each
 *           claimed entry takes state byte 0, the loop ordinal 0 then 1 in its
 *           +0x04 byte and the scratchpad work pointer in its +0x74 word, while
 *           work byte 0x0B is re-read and raised by one per claim.
 *           Finally it copies 256 halfwords from 0x80036C00 into 0x8003AC00
 *           unchanged, raises the shared flag byte at 0x80145988 to 1 and calls
 *           the shared helper 0x8015D71C with selector 0x100. The 0x18-byte
 *           frame keeps the return address at 0x14 and the saved loop ordinal
 *           at 0x10. Every literal the span encodes is written here. The
 *           near-sibling source stateInitWorkSlots of another overlay carries a
 *           different body - it clears the flag table at 0x801EF790, claims one
 *           slot with mode 0x67 and sets bit 0x8000 on the copied halfwords - so
 *           only its statement order and declaration style seeded this one.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedWorkSlots(void) {
  u8 slot;
  u32 slotOffset;
  u8 *published;
  u8 *queued;
  u32 *record;
  u32 *work;
  u16 *source;
  u16 *target;
  u32 count;

  g_battle_work[8] = battleCurrentLocalWork[8];
  work = (u32 *)g_battle_work;
  record = (u32 *)battleCurrentLocalWork;
  work[0xD] = record[0xD];
  work[0xE] = record[0xE];
  work[0xF] = record[0xF];
  ((u8 *)work)[0xB] = 0;
  g_battle_work[1]++;

  for (count = 0; count < 2; count++) {
    slot = (u8)claimFreeActionSlot(1u, 0x18u);
    slotOffset = slot << 4;
    slotOffset -= slot;
    slotOffset <<= 3;
    published = g_battle_work;
    D_801EC331[slotOffset] = 0;
    D_801EC334[slotOffset] = count;
    queued = g_battle_work;
    *(u32 *)&actionSlotPointerTable[slotOffset] = (u32)published;
    queued[0xB]++;
  }
  count = 0;
  target = PSX_PTR(u16, 0x8003AC00u);
  source = PSX_PTR(u16, 0x80036C00u);
  for (; count < 0x100; count++) {
    target[count] = source[count];
  }
  paletteStageSerialState = 1;
  requestResourceSelector(0x100);
}
