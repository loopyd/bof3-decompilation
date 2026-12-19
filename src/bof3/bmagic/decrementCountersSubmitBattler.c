#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle target byte at 0x80146384: bit 0x40 selects the battler
 * record pool and the three-added selector index, the same split the exact
 * siblings forwardSubmitSelectedGlobal and workSubmitSelectedRaise use. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Battler record pools selected by the work object byte 3: the 0x118-byte
 * stride entries at 0x801EB630 and the 0x140-byte stride entries at
 * 0x80145E90. */
extern u8 enemyReserveRecordsTable[]; /* @source 0x801EB630 @kind table */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind table */

/* Counter table selected by work byte 0xA: 12-byte records whose leading three
 * bytes this body decrements while the first one is non-zero. The fields are
 * signed: the guard reads the first byte sign-extended with lb, while each
 * decrement stores the truncated byte through a byte-width read-modify-write. */
typedef struct BmagicMagic08303CounterRecord {
  s8 counter_00;
  s8 counter_01;
  s8 counter_02;
  u8 pad_03[9];
} BmagicMagic08303CounterRecord;

extern BmagicMagic08303CounterRecord battleCounterRecordTable[]; /* @source 0x80145BD6 @kind table */

extern void submitBattleRecord(void *record); /* @source 0x80196718 @kind function */
extern void completeBattlerTarget(u8 index); /* @source 0x800AF814 @kind function */
extern void func_800AEEC8(u8 first, u8 second); /* @source 0x800AEEC8 @kind function */

/* @source 0x801EF55C
 * @behavior Reads the shared battle target byte at 0x80146384 and branches on
 *           its bit 0x40: when set it selects the 0x118-byte-stride enemy record
 *           at 0x801EB630 indexed by work byte 3 and sets the forwarded index to
 *           work byte 3 plus three; otherwise it selects the 0x140-byte-stride
 *           party record at 0x80145E90 indexed by work byte 3 and sets the
 *           forwarded index to work byte 3. While the leading signed byte of
 *           the 12-byte counter record selected by work byte 0xA in the
 *           0x80145BD6 table is non-zero, it decrements that record's three
 *           leading counter bytes, re-reading the scratchpad work pointer for
 *           the second and third decrements. It then re-reads the work pointer
 *           and pre-decrements work byte 9, returning through the shared
 *           epilogue while that byte is non-zero. On zero it submits the
 *           selected battler record through submitBattleRecord, forwards the selected
 *           index to completeBattlerTarget, passes work bytes 4 and 3 to func_800AEEC8,
 *           increments work byte 0xB and increments work byte 2. Takes no
 *           arguments and returns nothing; the 0x30-byte frame keeps $ra at
 *           0x2C and $s0 at 0x28 across the three calls. The entry word appears
 *           at payload offset 0x22FC inside the local table run at 0x801F0E74.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementCountersSubmitBattler(void) {
  u8 index;
  u8 *record;

  if (D_80146384 & 0x40) {
    index = g_battle_work[3] + 3;
    record = enemyReserveRecordsTable + g_battle_work[3] * 0x118u;
  } else {
    index = g_battle_work[3];
    record = partyWorkRecordTable + g_battle_work[3] * 0x140u;
  }
  if (battleCounterRecordTable[g_battle_work[0xA]].counter_00 != 0) {
    battleCounterRecordTable[g_battle_work[0xA]].counter_00--;
    battleCounterRecordTable[g_battle_work[0xA]].counter_01--;
    battleCounterRecordTable[g_battle_work[0xA]].counter_02--;
  }
  if (--g_battle_work[9] == 0) {
    submitBattleRecord(record);
    completeBattlerTarget(index);
    func_800AEEC8(g_battle_work[4], g_battle_work[3]);
    g_battle_work[0xB]++;
    g_battle_work[2]++;
  }
}
