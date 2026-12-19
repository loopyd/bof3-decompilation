#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 D_80146384; /* @source 0x80146384 @kind data */
extern u8 battlerWorkRecordsTable[]; /* @source 0x801EB2E8 @kind data */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind data */
extern u8 D_801EF9F5[]; /* @source 0x801EF9F5 @kind data */
extern u8 D_801EF9FD[]; /* @source 0x801EF9FD @kind data */
extern u8 D_801EF9FF[]; /* @source 0x801EF9FF @kind data */
extern u8 D_801EFA68[]; /* @source 0x801EFA68 @kind data */
extern u32 claimFreeRecord(void); /* @source 0x801EF900 @kind function */
extern void requestResourceSelector(s32 arg0); /* @source 0x8015D71C @kind function */
extern void raiseBattlerStatusFlag(u8 target, s32 flags); /* @source 0x800A9610 @kind function */

/* @source 0x801EF0D4
 * @behavior Per-frame work step of this overlay: entry 1 of the seven-word
 *           handler run at 0x801EF9B4 and entry 0 of the substep run at
 *           0x801EF9B8, which callWorkStepTable and callSubstepHandler index
 *           with work bytes 1 and 2. It first decrements work byte 0x09 and
 *           returns through the shared epilogue while that countdown is
 *           nonzero. On zero it reads the shared battle flag byte at
 *           0x80146384 and selects one template record by work byte 0x04:
 *           with bit 0x40 set the 0x118-stride table at 0x801EB2E8, otherwise
 *           the 0x140-stride table at 0x80145E90. It invokes the shared helper
 *           at 0x8015D71C with selector 0x100, copies the template byte 0x08
 *           and words 0x34, 0x38 and 0x3C into the work object, clears work
 *           byte 0x0B and advances work byte 0x02. It then runs three passes of
 *           the target-local record allocator claimFreeRecord, skipping the
 *           0xFF answer; for every claimed record it scales the returned byte
 *           by the 0x78 stride, clears record byte 0x01 at 0x801EF9F5, stamps
 *           the pass index into record byte 0x0B at 0x801EF9FF, stamps
 *           2 * pass + 1 into record byte 0x09 at 0x801EF9FD, publishes the
 *           work pointer read from 0x1F800044 into record word 0x74 at
 *           0x801EFA68, and increments work byte 0x0B through a fresh cell
 *           read. Finally it calls 0x800A9610 with work byte 0x04 and 0x10.
 *           Takes no arguments, returns nothing and reads or writes no other
 *           state; the 0x20-byte frame keeps $ra at 0x18, $s1 at 0x14 and $s0
 *           at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedPoolRecord(void) {
  u8 *record;
  u8 *work;
  u8 *published;
  u8 *counter;
  u8 *next;
  u32 value;
  u32 slotOffset;
  u8 slot;
  u8 index;

  if (--g_battle_work[9] == 0) {
    if (D_80146384 & 0x40) {
      record = battlerWorkRecordsTable + g_battle_work[4] * 0x118;
    } else {
      record = partyWorkRecordTable + g_battle_work[4] * 0x140;
    }
    requestResourceSelector(0x100);
    g_battle_work[8] = record[8];
    work = g_battle_work;
    *(u32 *)(work + 0x34) = *(u32 *)(record + 0x34);
    *(u32 *)(work + 0x38) = *(u32 *)(record + 0x38);
    value = *(u32 *)(record + 0x3C);
    work[0xB] = 0;
    next = g_battle_work;
    *(u32 *)(work + 0x3C) = value;
    next[2]++;
    for (index = 0; index < 3; index++) {
      slot = (u8)claimFreeRecord();
      if (slot != 0xFF) {
        slotOffset = slot << 4;
        slotOffset -= slot;
        slotOffset <<= 3;
        published = g_battle_work;
        D_801EF9F5[slotOffset] = 0;
        D_801EF9FF[slotOffset] = index;
        D_801EF9FD[slotOffset] = index * 2 + 1;
        counter = g_battle_work;
        *(u32 *)&D_801EFA68[slotOffset] = (u32)published;
        counter[0xB]++;
      }
    }
    raiseBattlerStatusFlag(g_battle_work[4], 0x10);
  }
}
