#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell: the battle code publishes the current
 * work record here and this handler reaches it through this cell. */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */

/* Acting battler selector of the main executable. Party records are indexed 0
 * to 2 and enemy records by selector minus 3, so this handler copies only from
 * the enemy run. */
extern u8 actingBattlerIndexState; /* @source 0x80146374 @kind data */

/* Enemy work-record run at 0x801EB630 in main executable RAM, outside this
 * overlay image, whose 0x118-byte stride the selector minus three indexes. */
extern u8 enemyReserveRecordsTable[]; /* @source 0x801EB630 @kind data */

/* Queued action-slot store at 0x801EC330 in main executable RAM, whose
 * 0x78-byte stride the claimed index scales. The original reaches each stamped
 * field as lui percent-hi plus addu plus sb of its own flat symbol, so the
 * fields keep their own declarations rather than one shared record base. */
extern u8 queuedSlotStoreTable[]; /* @source 0x801EC330 @kind data */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC332[]; /* @source 0x801EC332 @kind data */
extern u8 D_801EC335[]; /* @source 0x801EC335 @kind data */
extern u8 D_801EC336[]; /* @source 0x801EC336 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 D_801EC359[]; /* @source 0x801EC359 @kind data */

/* Shared slot allocator of the battle executable at 0x801E590C: claims an
 * entry of the queued slot store, records the two identity bytes and returns
 * the entry index in its low byte, or 0xFF when the pool holds no free entry.
 * This handler uses the low byte without testing that failure code. */
extern u32 claimFreeActionSlot(u32 arg0, u32 arg1); /* @source 0x801E590C @kind function */

/* The 0x74-byte work head moved into a claimed slot entry: 29 words, which
 * the original copies as seven 16-byte chunks plus a trailing word. */
typedef struct {
  u32 cells[29];
} SlotRecordHead;

/* @source 0x800C19CC
 * @behavior Overlay handler at 0x800C19CC of this payload's handler run: it
 *           loads the scratchpad work-record pointer published at the cell
 *           0x1F800044, returns unless the masked leading word of that record
 *           equals 0x00010700 and its byte 0x09 is zero, then claims an
 *           action-slot entry through claimFreeActionSlot with the identity
 *           pair (3, 4) and uses the low byte of the returned word as the slot
 *           index without testing the 0xFF no-free-entry code. It copies the
 *           0x74-byte enemy work head at actingBattlerIndexState minus three times the
 *           0x118-byte record stride from enemyReserveRecordsTable into the entry selected by
 *           slot times 0x78 at queuedSlotStoreTable as seven 16-byte chunks plus one
 *           trailing word, and stamps entry bytes +0x01 = 0, +0x02 = 0,
 *           +0x06 = 3, +0x05 = 4, +0x09 = 0 and +0x29 = 3. The entry word at
 *           +0x74 is untouched. It takes no arguments and returns nothing;
 *           the 0x18-byte frame keeps the return address at 0x10 across the
 *           single call. No word of this payload holds this address and no jal
 *           names it; the handler run table at 0x800C1F98 holds the word, so
 *           the indexed dispatcher selects this handler as its third entry.
 * @status partial
 * @match 97.50
 * @residual 78/80 instructions, 320->320 bytes; acting battler load precedes slot scaling
 */
void claimSlotHeadStamp(
    void) {
  u8 *work;
  u8 slot;
  s32 enemy;
  SlotRecordHead *head;

  work = D_1F800044;
  if ((*(u32 *)(void *)work & 0x00FFFF00u) != 0x00010700u) {
    return;
  }
  if (work[9] != 0) {
    return;
  }
  slot = (u8)claimFreeActionSlot(3u, 4u);
  head = (SlotRecordHead *)(queuedSlotStoreTable + slot * 0x78u);
  enemy = actingBattlerIndexState;
  enemy -= 3;
  *head = *(SlotRecordHead *)(enemyReserveRecordsTable + enemy * 0x118);
  D_801EC331[slot * 0x78u] = 0;
  D_801EC332[slot * 0x78u] = 0;
  D_801EC336[slot * 0x78u] = 3;
  D_801EC335[slot * 0x78u] = 4;
  D_801EC339[slot * 0x78u] = 0;
  D_801EC359[slot * 0x78u] = 3;
}
