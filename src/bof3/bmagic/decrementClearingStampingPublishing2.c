#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 D_80146384; /* @source 0x80146384 @kind data */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind table */
extern u8 battlerWorkRecordsTable[]; /* @source 0x801EB2E8 @kind data */
extern u8 D_801EF8C1[]; /* @source 0x801EF8C1 @kind data */
extern u8 D_801EF8CB[]; /* @source 0x801EF8CB @kind data */
extern u8 D_801EF8C9[]; /* @source 0x801EF8C9 @kind data */
extern u8 D_801EF934[]; /* @source 0x801EF934 @kind data */
extern u8 resourceReserveFreeRecord(void); /* @source 0x801EF7EC @kind function */
extern void submitBattleRecord(void *record); /* @source 0x80196718 @kind function */
extern s32 submitPositionEffect(void *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4); /* @source 0x8019651C @kind function */

/* @source 0x801EF048
 * @behavior Work-byte-1 handler entry 1 of the run based at 0x801EF8A0. It
 *           decrements scratchpad work byte 0x09 with a byte-width
 *           read-modify-write and tests the stored value masked to a byte, so
 *           the rest of the body runs only on the tick the countdown reaches
 *           zero. On that tick it selects a 0x118-byte enemy record at
 *           0x801EB2E8 when bit 0x40 of the shared battle target byte at
 *           0x80146384 is set, otherwise a 0x140-byte party record at
 *           0x80145E90, indexed by work byte 0x04. It copies that record's words
 *           0x34, 0x38 and 0x3C into the same work words, clearing work byte
 *           0xB between the last word read and that word's store, then resets
 *           work byte 0x09 to 0x10, clears work byte 0x0A and increments work
 *           byte 0x02. A loop of seven iterations then claims one record of the
 *           0x78-byte-stride pool at 0x801EF8C0 through resourceReserveFreeRecord
 *           and skips the iteration when the claim returns 0xFF. The returned
 *           index is scaled by 0x78 and the claimed record receives byte +0x01
 *           cleared, byte +0x0B set to the loop ordinal, byte +0x09 set to
 *           (ordinal << 2) + 1, the work-object pointer published at word +0x74
 *           and work byte 0xB incremented. After the loop it submits the selected
 *           battler record through submitBattleRecord, hands it to submitPositionEffect
 *           with offsets 0, 0, 0 and 1, and stores the returned effect byte in
 *           work byte 0x0A. The 0x28-byte frame keeps ra at 0x24, s2 at 0x20, s1
 *           at 0x1C and s0 at 0x18 across the calls; the countdown's cell load is
 *           issued before frame creation. Takes no arguments and returns
 *           nothing. The roles of the pool fields and of the shared calls remain
 *           offset- and address-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementClearingStampingPublishing(void) {
  u8 *work;
  u8 *record;
  u8 *clear9;
  u8 *slotWork;
  u8 *countWork;
  u8 index;
  u8 i;
  u32 offset;
  u32 word3C;

  if (--g_battle_work[0x09] == 0) {
    if (D_80146384 & 0x40) {
      record = battlerWorkRecordsTable + g_battle_work[0x04] * 0x118u;
    } else {
      record = partyWorkRecordTable + g_battle_work[0x04] * 0x140u;
    }
    work = g_battle_work;
    *(u32 *)&work[0x34] = *(u32 *)&record[0x34];
    *(u32 *)&work[0x38] = *(u32 *)&record[0x38];
    word3C = *(u32 *)&record[0x3C];
    work[0xB] = 0;
    *(u32 *)&work[0x3C] = word3C;
    clear9 = g_battle_work;
    clear9[0x09] = 0x10;
    g_battle_work[0x0A] = 0;
    g_battle_work[0x02]++;

    for (i = 0; i < 7; i++) {
      index = resourceReserveFreeRecord();
      if (index == 0xFF) {
        continue;
      }
      offset = index * 0x78;
      slotWork = PSX_REF(u8 *, 0x1F800044u);
      D_801EF8C1[offset] = 0;
      D_801EF8CB[offset] = i;
      D_801EF8C9[offset] = (i * 4) + 1;
      countWork = g_battle_work;
      *(u32 *)&D_801EF934[offset] = (u32)slotWork;
      countWork[0xB]++;
    }
    submitBattleRecord(record);
    g_battle_work[0x0A] = (u8)submitPositionEffect(record, 0, 0, 0, 1);
  }
}
