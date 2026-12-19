#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The original re-reads the cell for every access
 * group because the byte stores may alias it. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Counter table selected by the work object's unsigned byte 0xA: 12-byte
 * records whose leading three bytes this body decrements. Declaring the
 * record as a 12-byte struct makes the original stride scaling and folds the
 * field offsets into the relocation displacements, so the second counter is
 * accessed at +1 and the third relocation reads 0x80145BD8. */
typedef struct BmagicMagic16903CounterRecord {
    u8 counter_00;
    u8 counter_01;
    u8 counter_02;
    u8 pad_03[9];
} BmagicMagic16903CounterRecord;

extern BmagicMagic16903CounterRecord battleCounterRecordTable[]; /* @source 0x80145BD6 @kind table */

/* Shared local work-record table at 0x80145E90, 0x140 bytes per record. The
 * selected record is submitted through submitBattleRecord when the countdown ends. */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind table */

/* Shared main-executable record submit helper, bound by this target's
 * generated undefined-funcs map; it receives the selected record pointer. */
extern void submitBattleRecord(void *arg0); /* @source 0x80196718 @kind function */

/* Shared main-executable helper, bound by this target's generated
 * undefined-funcs map; the original passes the zero-extended byte 4 of the
 * work object. */
extern void completeBattlerTarget(u8 arg0); /* @source 0x800AF814 @kind function */

/* @source 0x801EF688
 * @behavior Entry 8 (index 8, word at 0x801EEC24) of the thirteen-word code
 *           pointer run at 0x801EEC04 that dispatchWorkState copies into its
 *           own frame and calls through work byte 1 scaled by four, so no jal
 *           in the payload names this body. It reads work byte 4 into a local,
 *           then decrements, byte by byte, bytes 0x0, 0x1 and 0x2 of the
 *           12-byte record selected by work byte 0xA in the 0x80145BD6 table:
 *           every access re-reads the work cell, scales the selector by the
 *           12-byte stride and performs a byte-width read-modify-write. It
 *           then re-reads the cell and pre-decrements work byte 9 the same way
 *           and tests the stored byte against zero. Only when the countdown
 *           reaches zero does it submit the 0x140-byte record at 0x80145E90
 *           selected by the saved work byte 4 through submitBattleRecord, call
 *           completeBattlerTarget with a fresh read of work byte 4, and increment work
 *           byte 2. Takes no arguments and returns nothing; the 0x28-byte
 *           frame keeps $ra at 0x20. The roles of the helper calls and slot
 *           fields stay literal. Shape evidence: the record declaration and
 *           statement order follow the exact family siblings
 *           decrementCountersSubmit and stateCountersSubmitRecord, and the
 *           early work-byte-4 local follows decrementSubmitSelectedStore. The
 *           payload comparison of all 398 binaries under out/binaries found
 *           only this target's own offset 0xA88, so no byte-identical twin
 *           exists and the clone route was declined.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementCountersSubmitRecord(void) {
    u8 index;
    u8 *record;

    index = g_battle_work[4];
    battleCounterRecordTable[g_battle_work[0xA]].counter_00--;
    battleCounterRecordTable[g_battle_work[0xA]].counter_01--;
    battleCounterRecordTable[g_battle_work[0xA]].counter_02--;
    record = partyWorkRecordTable + index * 0x140u;
    if (--g_battle_work[9] == 0) {
        submitBattleRecord(record);
        completeBattlerTarget(g_battle_work[4]);
        g_battle_work[2]++;
    }
}
