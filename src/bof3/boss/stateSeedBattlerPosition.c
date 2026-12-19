#include "bof3/bof3.h"

/* Party action record row: the 0x140-byte rows the battle image indexes as
 * BattlePartyActionRecord (include/bof3/battle/battle15_internal.h), whose
 * first two words are the coordinate pair this handler copies. This overlay
 * does not include the battle target header, so it binds the row shape it
 * reads, the same way the boss and bmagic seeds index this run. */
typedef struct Boss054PartyActionRow {
  u32 coord_00;
  u32 coord_04;
  u8 unk_08[0x140 - 0x08];
} Boss054PartyActionRow;

/* Enemy action record row: the 0x118-byte rows the battle image indexes as
 * BattleEnemyActionRecord, whose first two words are that record's coordinate
 * pair. */
typedef struct Boss054EnemyActionRow {
  u32 coord_00;
  u32 coord_04;
  u8 unk_08[0x118 - 0x08];
} Boss054EnemyActionRow;

/* Party action record array in main RAM, outside this overlay image. The
 * 0x140-byte stride is carried by the row type so the subscript scale is the
 * record stride, and the index keeps the selection byte as its own value. No
 * target-map row is added here. */
extern Boss054PartyActionRow sharedPositionXState[]; /* @source 0x80145EC4 @kind table */

/* Enemy action record array in main RAM, outside this overlay image, indexed
 * at the selection byte minus three so its rows continue the party slots. No
 * target-map row is added here. */
extern Boss054EnemyActionRow enemyActionRecordTable[]; /* @source 0x801EB664 @kind table */

/* Scratchpad work-object pointer cell, bound as g_battle_work by this target's
 * own map and reached through that named symbol so the original re-reads the
 * cell before each access group. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle selection byte in main RAM, outside this overlay image: party
 * records are 0, 1 and 2 and enemy records are 3 and above. The original reads
 * it once before the below-three test for the first record word of both arms
 * and again after the first work store for the second record word (lbu at
 * 0x800C1E5C and 0x800C1EB8 through the same address register), so the second
 * read uses a volatile view while the first shares the condition read. */
extern u8 D_80146384; /* @source 0x80146384 @kind data */

/* Shared main-executable lookup helper at 0x8014DD3C, outside this overlay
 * image: this handler passes the record id 0x1D3 and drops the result, the
 * same one-argument shape the sibling boss sources declare for it. */
extern void applyMainLookupRecord(s32 entry); /* @source 0x8014DD3C */

/* Shared main-executable resource request helper at 0x8014D6B8, outside this
 * overlay image: this handler passes 3 and drops the result, the same
 * one-argument form this overlay's publishSavedRestorePrevious calls with 2. */
extern void selectActiveWorkSequence(u32 resource); /* @source 0x8014D6B8 */

/* @source 0x800C1E0C
 * @behavior Step handler held as entry 10 of the thirteen-word handler run at
 *           0x800C1804; the payload holds no jal naming this span. It first
 *           calls the shared lookup helper 0x8014DD3C with 0x1D3. It then
 *           reads the shared battle selection byte 0x80146384: while that byte
 *           is below three it copies words 0 and 4 of the 0x140-byte party
 *           action record 0x80145EC4 indexed by the byte into work words 0x34
 *           and 0x38, otherwise words 0 and 4 of the 0x118-byte enemy action
 *           record 0x801EB664 indexed by the byte minus three. It then reloads
 *           the work pointer and writes the work record: stores -16 into word
 *           0x20, reads halfword 0x3E into a local, clears byte 0x5D, reloads
 *           the pointer cell for the next store, clears word 0x14, adds 0x800
 *           to the read halfword and stores it back, clears byte 0x5E through
 *           that reloaded pointer, and clears bytes 0x5F, 0x5C, 0x24, 0x48 and
 *           0x2A each through its own reload of the pointer cell; it stores 2
 *           into byte 0x29, requests resource 3 through 0x8014D6B8 with the
 *           byte-0x29 store filling the call delay slot, reloads the work
 *           pointer and increments work byte 2 by one. The 0x18-byte frame
 *           keeps $ra at 0x10; the body takes no arguments and returns
 *           nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedBattlerPosition(void) {
  u8 *sel;
  u8 *work;
  u8 *state;
  u8 *fresh;
  u16 dist;

  applyMainLookupRecord(0x1D3);
  sel = &D_80146384;
  if (sel[0] < 3u) {
    work = g_battle_work;
    *(u32 *)(work + 0x34) = sharedPositionXState[sel[0]].coord_00;
    *(u32 *)(work + 0x38) = sharedPositionXState[*(volatile u8 *)sel].coord_04;
  } else {
    work = g_battle_work;
    *(u32 *)(work + 0x34) = enemyActionRecordTable[sel[0] - 3u].coord_00;
    *(u32 *)(work + 0x38) = enemyActionRecordTable[*(volatile u8 *)sel - 3u].coord_04;
  }
  state = g_battle_work;
  *(s32 *)(state + 0x20) = -16;
  dist = *(u16 *)(state + 0x3E);
  state[0x5D] = 0;
  fresh = g_battle_work;
  *(u32 *)(state + 0x14) = 0;
  *(u16 *)(state + 0x3E) = (u16)(dist + 0x800);
  fresh[0x5E] = 0;
  g_battle_work[0x5F] = 0;
  g_battle_work[0x5C] = 0;
  g_battle_work[0x24] = 0;
  g_battle_work[0x48] = 0;
  g_battle_work[0x2A] = 0;
  g_battle_work[0x29] = 2;
  selectActiveWorkSequence(3);
  g_battle_work[2]++;
}
