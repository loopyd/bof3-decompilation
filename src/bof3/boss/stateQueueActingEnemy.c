#include "bof3/bof3.h"

/* Shared action-slot pool of the main battle image at 0x801EC330 in main RAM,
 * outside this overlay image. Each slot has a 0x78-byte stride; the original
 * reaches the copied head through one base computed from queuedSlotStoreTable but
 * reaches every stamped field as `lui $at,%hi(ADDR)` + `addu $at,$at,offset` +
 * `sb %lo(ADDR)($at)`, so each stamped field keeps its own flat symbol. */
extern u8 queuedSlotStoreTable[]; /* @source 0x801EC330 @kind data */
extern u8 D_801EC331[]; /* @source 0x801EC331 @kind data */
extern u8 D_801EC332[]; /* @source 0x801EC332 @kind data */
extern u8 D_801EC335[]; /* @source 0x801EC335 @kind data */
extern u8 D_801EC336[]; /* @source 0x801EC336 @kind data */
extern u8 D_801EC339[]; /* @source 0x801EC339 @kind data */
extern u8 D_801EC359[]; /* @source 0x801EC359 @kind data */

/* Enemy work record array at 0x801EB630 in main RAM, scaled by the 0x118-byte
 * stride that the acting battler selector minus three indexes. Only its
 * 0x74-byte head is copied, which the original moves as seven 16-byte chunks
 * plus one trailing word. */
extern u8 enemyReserveRecordsTable[]; /* @source 0x801EB630 @kind data */

/* Acting battler selector at 0x80146374; party records are indexed 0 to 2 and
 * enemy records by selector minus three. This body reloads it after the slot
 * claim when it computes the copy source. */
extern u8 actingBattlerIndexState; /* @source 0x80146374 @kind data */

/* Shared main-executable action-slot allocator at 0x801E590C, bound through
 * this target's generated undefined-funcs map. Its exact battle lift
 * claimFreeActionSlot scans the 0x30-entry pool at queuedSlotStoreTable for the first
 * entry whose byte +0 has bit 0 clear, marks it active, stores arg0 at +0x06
 * and arg1 at +0x05, and returns the entry index, or 0xFF when none is free.
 * This call site truncates the answer to its low byte and never tests that
 * failure code. */
extern u32 func_801E590C(u32 arg0, u32 arg1); /* @source 0x801E590C @kind function */

/* The 0x74-byte work head this body copies out of an enemy record: 29 words,
 * which the original moves as seven 16-byte chunks plus one trailing word. */
typedef struct Boss03616EnemyWorkHead {
  u32 cells[29];
} Boss03616EnemyWorkHead;

/* @source 0x800C1B6C
 * @behavior Overlay work-state handler: the payload's in-image pointer words
 *           that name it are 0x800C207C, entry 6 of the byte-2 run based at the
 *           interior word 0x800C2064 of the reviewed row stepDispatchTable (and entry
 *           4 of the byte-2 run based at 0x800C206C), and 0x800C20B8, entry 2
 *           of the run tail based at 0x800C20B0 that the byte-indexed
 *           dispatcher at 0x800C1D40 indexes; no jal in the payload names it.
 *           It loads the work-record pointer published at the scratchpad
 *           pointer cell 0x1F800044, masks that record's leading word with
 *           0xFFFF00 and compares the result against 0x10700; when unequal it
 *           returns without touching any state. When equal it calls the shared
 *           main-executable action-slot allocator 0x801E590C with the constant
 *           pair (3, 3), takes the zero-extended low byte of the answer as the
 *           index of the 0x78-byte-stride pool at 0x801EC330 without testing a
 *           failure code, and copies the 0x74-byte enemy work head at
 *           0x801EB630 of the record selected by the acting battler byte
 *           0x80146374 minus three into that slot. It then stamps the slot's
 *           flat-symbol bytes in the original order with 0x01 = 0, 0x02 = 0,
 *           0x06 = 3, 0x05 = 3, 0x09 = 0 and 0x29 = 3, re-deriving the
 *           0x78-byte slot offset for every stamp. It takes no arguments,
 *           writes no other state, and the 0x18-byte frame keeps only $ra at
 *           0x10 across the one call. The copy loop, flat-symbol stamps and
 *           declaration style follow the exact boss sibling claimHeadHeadStamp
 *           at 0x800C238C, which copies the same 0x74-byte head through the
 *           same allocator entry; this span's own bytes supply the masked
 *           0x10700 guard, the (3, 3) claim pair, the enemy-indexed source and
 *           all six stamped values. Roles of the copied head, of the mask and
 *           of the stamped bytes stay offset-anchored.
 * @status partial
 * @match 93.33
 * @residual 70/75 instructions, 300->300 bytes; copy tail register/scheduling order
 */
void stateQueueActingEnemy(void) {
  u8 slot;
  s32 enemy;

  if ((*(u32 *)(void *)SPAD_PTR_SLOT(u8, 0x44u) & 0xFFFF00u) == 0x10700u) {
    slot = (u8)func_801E590C(3u, 3u);
    enemy = actingBattlerIndexState;
    enemy -= 3;
    *(Boss03616EnemyWorkHead *)(queuedSlotStoreTable + slot * 0x78u) =
        *(Boss03616EnemyWorkHead *)(enemyReserveRecordsTable + enemy * 0x118);
    D_801EC331[slot * 0x78u] = 0;
    D_801EC332[slot * 0x78u] = 0;
    D_801EC336[slot * 0x78u] = 3;
    D_801EC335[slot * 0x78u] = 3;
    D_801EC339[slot * 0x78u] = 0;
    D_801EC359[slot * 0x78u] = 3;
  }
}
