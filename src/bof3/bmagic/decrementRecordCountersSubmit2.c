#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The original re-reads the cell before every counter
 * access group because a store through the loaded pointer may alias it. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Counter table selected by work byte 0xA: a row of 12-byte records whose
 * leading three bytes are the counters decremented here. The original reaches
 * each counter as a field of the selected record, so the base carries the
 * 12-byte scale and the +0/+1/+2 field offsets; the third counter therefore
 * relocates at 0x80145BD8. This is the same table and access form the exact
 * sibling decrementRecordCountersSubmit in emi/bmagic/magic167/03 uses. */
typedef struct BmagicMagic08603CounterRecord {
  u8 counter_00;
  u8 counter_01;
  u8 counter_02;
  u8 pad_03[9];
} BmagicMagic08603CounterRecord;

extern BmagicMagic08603CounterRecord battleCounterRecordTable[]; /* @source 0x80145BD6 @kind table */

/* Shared battle record pointer cell at 0x8014638C, outside this payload. Its
 * word is loaded before the counter updates and handed unchanged to the submit
 * helper on the zero path, so this span keeps the record local explicit. */
extern u8 *battleSourceRecordState; /* @source 0x8014638C @kind unknown */

/* Shared battle byte at 0x80146384, forwarded to completeBattlerTarget on the zero
 * path. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Shared submit and status helpers of the main executable. */
extern void submitBattleRecord(void *record); /* @source 0x80196718 @kind function */
extern void completeBattlerTarget(u8 value); /* @source 0x800AF814 @kind function */

/* @source 0x801EF024
 * @behavior Entry 4 of the six-word work byte 1 handler run at 0x801EEC04
 *           (0x801EEC94, 0x801EEE44, 0x801EEEE0, 0x801EEFF0, 0x801EF024,
 *           0x801EF168), which the entry dispatcher at 0x801EEC1C copies into
 *           its 0x30-byte frame and invokes with the scratchpad work object's
 *           unsigned byte 1 scaled by four, so no jal in this payload names
 *           this address. It loads the shared battle record pointer cell at
 *           0x8014638C once before the counter updates, then decrements the
 *           leading three bytes of the 12-byte counter record selected by work
 *           byte 0xA in the table at 0x80145BD6, re-reading the scratchpad
 *           work pointer cell at 0x1F800044 and the selector for each group.
 *           It then re-reads the cell and selector once more and tests the
 *           selected record's signed leading counter with lb; only when that
 *           byte reads zero does it submit the loaded record through
 *           submitBattleRecord, forward the shared byte at 0x80146384 to
 *           completeBattlerTarget, and increment work byte 1 through a fresh read of
 *           the pointer cell. Takes no arguments, returns nothing and keeps a
 *           0x28-byte frame holding only $ra at 0x20. The counter record and
 *           both global cells stay address-anchored; the statement order and
 *           operand forms follow the exact sibling decrementRecordCountersSubmit
 *           in emi/bmagic/magic167/03, written with this span's own early
 *           record-cell load.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementRecordCountersSubmit(void) {
  u8 *record;

  record = battleSourceRecordState;
  battleCounterRecordTable[g_battle_work[0xA]].counter_00--;
  battleCounterRecordTable[g_battle_work[0xA]].counter_01--;
  battleCounterRecordTable[g_battle_work[0xA]].counter_02--;
  if ((s8)battleCounterRecordTable[g_battle_work[0xA]].counter_00 == 0) {
    submitBattleRecord(record);
    completeBattlerTarget(D_80146384);
    g_battle_work[1]++;
  }
}
