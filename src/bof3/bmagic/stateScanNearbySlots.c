#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The first load precedes frame creation; the tail
 * re-reads the cell for the optional byte 0xA step and the byte 9 check. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad halfword at 0x1F800000: receives work-object byte 9 shifted left
 * four as the published radius. */
extern s16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* Per-slot flag table at 0x801EF790, cleared by the overlay initializer and
 * tested and stamped -1 here. The original reads it signed. */
extern s8 D_801EF790[]; /* @source 0x801EF790 @kind data */

/* Shared battle target byte at 0x80146374, compared against the selector. */
extern u8 actingBattlerIndexState; /* @source 0x80146374 @kind unknown */

/* Enemy record table base at 0x801EB630 in main executable RAM; this body
 * indexes one record per selector at the 0x118-byte stride. */
extern u8 enemyReserveRecordsTable[]; /* @source 0x801EB630 @kind data */

/* Shared main-RAM flag word whose low bit gates the optional byte 0xA step. */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */

/* Shared main-executable battler status helper: reports nonzero when the
 * selector is unavailable and is consumed as an unsigned byte. */
extern u8 func_801DB524(u8 arg0); /* @source 0x801DB524 */

/* Shared main-executable helper invoked with the selector and mode 0x10. */
extern void raiseBattlerStatusFlag(u8 arg0, u32 arg1); /* @source 0x800A9610 */

/* Same-target spatial dominance predicate over a record at 0x801EB630. */
extern s32 recordWithinPositionRadius(u8 *record);

/* @source 0x801EEF84
 * @behavior Per-frame work handler selected through the handler table at
 *           0x801EF770. It first adds 2 to work-object byte 9 through the
 *           scratchpad pointer cell at 0x1F800044 and publishes that new byte
 *           shifted left four into the scratchpad halfword at 0x1F800000. It
 *           then walks the eight slots 0 through 7, skipping each whose signed
 *           flag at 0x801EF790 is nonzero; for a clear slot it forms the
 *           selector (slot index minus its raw counter plus 3 masked to a
 *           byte), skips the slot when the status helper at 0x801DB524 answers
 *           nonzero, skips when recordWithinPositionRadius of the enemy record
 *           at 0x801EB630 plus slot times 0x118 answers zero, and skips when
 *           the shared target byte at 0x80146374 already equals the slot plus
 *           three. Otherwise it stamps -1 into the signed flag table and calls
 *           raiseBattlerStatusFlag with the selector and 0x10. After the walk it tests
 *           bit 0 of the shared word at 0x80143E6C and, when set, advances work
 *           byte 0xA by one while below 0x20. Finally it re-reads the work
 *           pointer cell and advances work byte 2 by one when work byte 9
 *           equals 0x60. Takes no arguments, returns nothing and writes no
 *           other state; the 0x20-byte frame keeps $ra, $s2, $s1 and $s0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateScanNearbySlots(void) {
  u8 *work;
  u32 index;
  u8 slot;
  u8 selector;

  g_battle_work[9] += 2;
  scratchpadTypeFlagsTable = g_battle_work[9] << 4;
  index = 0;
  do {
    slot = (u8)index;
    if (D_801EF790[slot] == 0) {
      selector = (u8)(index + 3);
      if (func_801DB524(selector) == 0) {
        if (recordWithinPositionRadius(enemyReserveRecordsTable + slot * 0x118) != 0) {
          if (actingBattlerIndexState != slot + 3) {
            D_801EF790[slot] = -1;
            raiseBattlerStatusFlag(selector, 0x10);
          }
        }
      }
    }
    index++;
  } while ((u8)index < 8);
  if (D_80143E6C & 1) {
    work = g_battle_work;
    if (work[0xA] < 0x20) {
      work[0xA] = work[0xA] + 1;
    }
  }
  work = g_battle_work;
  if (work[9] == 0x60) {
    work[2]++;
  }
}
