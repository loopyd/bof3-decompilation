#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, the cell this overlay publishes its
 * active work record in; the target map binds it as g_battle_work and the
 * sibling publishSavedRestorePrevious reaches it through this named symbol so
 * each access re-reads the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle selection byte in main RAM, outside this overlay image: party
 * records are 0, 1 and 2 and enemy records are 3 and above. Read once for the
 * battler-status helper call and once after it, so the original materializes
 * the address once into a callee-saved register and reads offset zero both
 * times. No target-map row is added here. */
extern u8 D_80146384; /* @source 0x80146384 @kind data */

/* Party battler work-record run in main RAM, outside this overlay image: the
 * 0x140-byte rows of the party battlers whose state byte sits at offset 1, the
 * same byte-1 state the battle source stateClearStatusBits reads from this
 * run. No target-map row is added here. */
typedef struct Boss054PartyBattlerRecord {
  u8 unk_00;
  u8 state;
  u8 unk_02[0x140 - 0x02];
} Boss054PartyBattlerRecord;

/* Enemy battler work-record run in main RAM, outside this overlay image: the
 * 0x118-byte rows of the enemy battlers whose state byte sits at offset 1, the
 * same byte-1 state the battle source stateClearStatusBits reads from this
 * run. */
typedef struct Boss054EnemyBattlerRecord {
  u8 unk_00;
  u8 state;
  u8 unk_02[0x118 - 0x02];
} Boss054EnemyBattlerRecord;

extern Boss054PartyBattlerRecord partyWorkRecordTable[]; /* @source 0x80145E90 @kind table */
extern Boss054EnemyBattlerRecord enemyReserveRecordsTable[]; /* @source 0x801EB630 @kind table */

/* Shared battler-status helper of the main executable at 0x801DB524, outside
 * this overlay image. Its byte answer is truncated with andi 0xFF and tested
 * against zero, the byte-wide contract the battle and bmagic sources declare. */
extern u8 func_801DB524(u8 arg0); /* @source 0x801DB524 */

/* @source 0x800C1C18
 * @behavior Step handler held as entry 4, 6 and 8 of the ten-word handler run
 *           at 0x800C1804 that callStateTableFrame copies into its frame and
 *           indexes by work-record byte 1; the payload holds no jal naming
 *           this span. It reads the work-record pointer published at the
 *           scratchpad cell 0x1F800044 and returns untouched while that
 *           record's byte 0x0A is non-zero. Otherwise it calls the shared
 *           battler-status helper 0x801DB524 with the shared battle selection
 *           byte 0x80146384, holding that byte address in a callee-saved
 *           register across the call; a non-zero byte answer stores 9 into
 *           work byte 1 and returns. When the answer is zero it reads the
 *           state byte of the battler work record that the selection byte
 *           picks: the 0x140-byte party run at 0x80145E90 while the selection
 *           byte is below three, otherwise the 0x118-byte enemy run at
 *           0x801EB630 indexed by the selection byte minus three. If that
 *           record state byte is not 6 it increments work byte 1 by one at
 *           byte width, and it returns without writing when the record byte is
 *           6. The 0x18-byte frame keeps $ra at 0x14 and the selection-byte
 *           address at 0x10; the body takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceBattlerStep(void) {
  u8 *sel;
  u32 state;

  if (g_battle_work[0x0A] != 0) {
    return;
  }
  sel = &D_80146384;
  if (func_801DB524(sel[0]) != 0) {
    g_battle_work[1] = 9;
    return;
  }
  if (sel[0] < 3u) {
    state = partyWorkRecordTable[sel[0]].state;
  } else {
    state = enemyReserveRecordsTable[sel[0] - 3u].state;
  }
  if (state != 6) {
    g_battle_work[1] = (u8)(g_battle_work[1] + 1);
  }
}
