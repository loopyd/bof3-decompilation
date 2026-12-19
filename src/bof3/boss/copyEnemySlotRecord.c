#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell: the battle code publishes the scratch
 * work record here and every access reaches it through this cell. Declared as a
 * named cell so each load folds to lui plus an offset load, and because a store
 * through the loaded pointer may alias the cell the original re-reads it for
 * work bytes 0x0A, 0x00 and 0x02 instead of carrying one fetched value through
 * the tail. */
extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* Acting battler selector of the main executable. Party records are indexed 0
 * to 2 and enemy records by selector minus 3, so this handler copies only from
 * the enemy run. Splat binds the address through this target's generated
 * undefined_syms_auto.txt, so no target-map row is added here. */
extern u8 actingBattlerIndexState; /* @source 0x80146374 @kind unknown */

/* Enemy work-record array at 0x801EB630 in main executable RAM, outside this
 * overlay's image, whose 0x118-byte stride the acting battler selector minus
 * three indexes. Only its 0x74-byte head is copied, which the original moves as
 * seven 16-byte rounds plus one trailing word. Splat binds the address through
 * this target's generated undefined_syms_auto.txt. */
extern u8 enemyReserveRecordsTable[]; /* @source 0x801EB630 @kind unknown */

/* Queued action-slot store at 0x801EC330 in main executable RAM, whose
 * 0x78-byte stride the claimed index scales. The original reaches the copied
 * head through one base computed from queuedSlotStoreTable but reaches every stamped
 * field as lui percent-hi plus addu plus sb or sw of its own address, so the
 * fields keep the offsets this struct records. */
typedef struct Boss033QueuedSlot {
  u8  unk_00;
  u8  unk_01;
  u8  unk_02;
  u8  unk_03;
  u8  unk_04;
  u8  unk_05;
  u8  unk_06;
  u8  pad_07[2];
  u8  unk_09;
  u8  pad_0a;
  u8  unk_0b;
  u8  pad_0c[0x68];
  u32 ptr_74;
} Boss033QueuedSlot;

extern Boss033QueuedSlot queuedSlotStoreTable[]; /* @source 0x801EC330 @kind unknown */

/* The 0x74-byte enemy work head this handler copies into a claimed slot entry:
 * 29 words, which the original moves as seven 16-byte rounds plus one trailing
 * word. */
typedef struct Boss033EnemyHead {
  u32 cells[29];
} Boss033EnemyHead;

/* Shared slot allocator of the battle executable at 0x801E590C. It claims an
 * entry of the queued slot store, records the two identity bytes and returns
 * the entry index in its low byte, or 0xFF when the pool holds no free entry.
 * This handler keeps the returned word and uses its low byte without testing
 * that failure code. */
extern u32 claimFreeActionSlot(u32 arg0, u32 arg1); /* @source 0x801E590C @kind function */

/* @source 0x800C18E4
 * @behavior Byte-1 handler entry 12 of this overlay code-pointer run based at
 *           0x800C275C, the table the overlay entry dispatcher
 *           callStateTable275Boss indexes with work byte 1 scaled by four; run
 *           word 12 at 0x800C278C holds this address and no jal in this payload
 *           names it. It first claims a queued action-slot entry through the
 *           shared allocator claimFreeActionSlot with the constant pair (3, 6),
 *           keeps the returned word and uses its low byte as the slot index
 *           without testing the allocator 0xFF failure code. It scales that
 *           index by the 0x78-byte slot stride to copy the 0x74-byte head of the
 *           enemy work record at 0x801EB630 selected by the acting battler byte
 *           0x80146374 minus three at the 0x118-byte enemy stride into the
 *           claimed entry of queuedSlotStoreTable; the original moves the head as seven
 *           16-byte rounds plus one trailing word. It then stamps the entry
 *           bytes in the original order with +0x06 = 3, +0x05 = 6, +0x01 = 0,
 *           +0x02 = 0, +0x03 = 0, +0x04 = 0 and +0x0B = the slot index,
 *           re-deriving the 0x78-byte offset from the saved allocator word. It
 *           loads the scratch work object published at the pointer cell
 *           0x1F800044, publishes it in the entry word at +0x74, writes the slot
 *           index into work byte 0x09, then re-reads the cell three times to
 *           write 0x10 into work byte 0x0A, raise bit 0x40 of work byte 0x00
 *           and advance work byte 0x02, the work step index, by one. Takes no
 *           arguments and returns nothing; the 0x18-byte frame only keeps the
 *           return address at 0x10 across the one call. The roles of the
 *           allocator pair (3, 6), of the stamped entry bytes, of the copied
 *           enemy head and of work bytes 0x00, 0x02, 0x09 and 0x0A beyond those
 *           measured stores are not established, so the name describes the
 *           measured copy and state stores.
 * @status exact
 * @match 100.00
 * @residual none
 */
void copyEnemySlotRecord(
    void) {
  Boss033EnemyHead *src;
  Boss033QueuedSlot *record;
  u8 *work;
  u8 slot;
  s32 enemy;

  slot = (u8)claimFreeActionSlot(3u, 6u);
  enemy = actingBattlerIndexState;
  enemy -= 3;
  record = &queuedSlotStoreTable[slot];
  src = (Boss033EnemyHead *)&enemyReserveRecordsTable[enemy * 0x118];
  *(Boss033EnemyHead *)record = *src;
  queuedSlotStoreTable[slot].unk_06 = 0x3;
  queuedSlotStoreTable[slot].unk_05 = 0x6;
  queuedSlotStoreTable[slot].unk_01 = 0x0;
  queuedSlotStoreTable[slot].unk_02 = 0x0;
  queuedSlotStoreTable[slot].unk_03 = 0x0;
  queuedSlotStoreTable[slot].unk_04 = 0x0;
  queuedSlotStoreTable[slot].unk_0b = slot;
  work = scratchpadWorkPointer;
  queuedSlotStoreTable[slot].ptr_74 = (u32)work;
  work[0x9] = slot;
  work = scratchpadWorkPointer;
  work[0xA] = 0x10;
  work = scratchpadWorkPointer;
  work[0x0] |= 0x40;
  work = scratchpadWorkPointer;
  work[0x2] += 1;
}
