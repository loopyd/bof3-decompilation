#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Counter table selected by work byte 0xA: a row of 12-byte records whose
 * leading three bytes are the counters decremented here. The original reaches
 * each byte as a field of the selected record, so the base carries the
 * 12-byte scale and the +0/+1/+2 field offsets; the third counter therefore
 * relocates at 0x80145BD8. */
typedef struct BmagicMagic16703CounterRecord {
    u8 counter_00;
    u8 counter_01;
    u8 counter_02;
    u8 pad_03[9];
} BmagicMagic16703CounterRecord;

extern BmagicMagic16703CounterRecord battleCounterRecordTable[]; /* @source 0x80145BD6 @kind table */

/* Shared battle record pointer cell at 0x8014638C, outside this payload. */
extern u8 *battleSourceRecordState; /* @source 0x8014638C @kind unknown */

/* Shared battle byte at 0x80146384, forwarded when the selected record's
 * leading counter reaches zero. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Shared submit and status helpers of the main executable. */
extern void submitBattleRecord(void *record); /* @source 0x80196718 @kind function */
extern void completeBattlerTarget(u8 value); /* @source 0x800AF814 @kind function */

/* @source 0x801EF080
 * @behavior Entry 4 of the six-word work byte 1 handler run at 0x801EEC04
 *           (0x801EEC94, 0x801EEE88, 0x801EEF38, 0x801EF048, 0x801EF080,
 *           0x801EF1C8), which the dispatcher dispatchWorkStep copies into its
 *           0x30-byte frame and invokes with the scratchpad work object's
 *           unsigned byte 1 scaled by four, so no jal in this payload names
 *           this address. It decrements the leading three bytes of the
 *           12-byte counter record selected by work byte 0xA, re-reading the
 *           work pointer cell at 0x1F800044 and the record selector for each
 *           group, then re-reads both once more and tests the selected
 *           record's signed leading counter. Only when that byte reads zero
 *           does it submit the record read from cell 0x8014638C through
 *           submitBattleRecord, invoke completeBattlerTarget with the shared byte at
 *           0x80146384, and increment work byte 1 through a fresh read of the
 *           work pointer cell. Takes no arguments, returns nothing and keeps
 *           a 0x28-byte frame holding only $ra at 0x20. The counter record and
 *           the two global cells stay address-anchored; the statement order
 *           and expression forms follow the exact sibling
 *           decrementCountersSubmit, which performs the same three counter
 *           decrements and the same submit/advance tail on this target family.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementRecordCountersSubmit(void) {
    battleCounterRecordTable[g_battle_work[0xA]].counter_00--;
    battleCounterRecordTable[g_battle_work[0xA]].counter_01--;
    battleCounterRecordTable[g_battle_work[0xA]].counter_02--;
    if ((s8)battleCounterRecordTable[g_battle_work[0xA]].counter_00 == 0) {
        submitBattleRecord(battleSourceRecordState);
        completeBattlerTarget(D_80146384);
        g_battle_work[1]++;
    }
}
