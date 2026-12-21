#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work. The compiled original re-materialises the cell address
 * with its own lui/lw pair at the tail, so the increment is written through
 * this symbol. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Acting battler selector at 0x80146374 in main-executable RAM, outside this
 * overlay's image. It indexes the 0x140-byte-stride first halfword table with
 * its own byte offset. */
extern u8 actingBattlerIndexState; /* @source 0x80146374 @kind data */

/* Battle target selector at 0x80146384 in main-executable RAM, outside this
 * overlay's image. Values from three upward index the 0x118-byte-stride
 * record table after subtracting three. */
extern u8 D_80146384; /* @source 0x80146384 @kind unknown */

/* Leading halfword of the 0x140-byte-stride shared work-record table at
 * 0x80145F28 in main-executable RAM, scaled by actingBattlerIndexState. */
extern u8 partyRankingValueTable[]; /* @source 0x80145F28 @kind data */

/* One 0x118-byte enemy record row based at 0x801EB6C8 in main-executable RAM.
 * Only the halfword at +0x00, the byte at +0x02 and the halfword at +0x10 are
 * read here. */
typedef struct BmagicTargetRecordRow {
  u16 unk_00;
  u8 unk_02;
  u8 unk_03[0xD];
  u16 unk_10;
  u8 unk_12[0x118 - 0x12];
} BmagicTargetRecordRow;

extern BmagicTargetRecordRow enemyDropItemTable[]; /* @source 0x801EB6C8 @kind table */

/* Signed byte chance weight table of this overlay data tail at 0x801EF078. */
extern s8 tableChanceWeight[]; /* @source 0x801EF078 @kind table */

/* Shared main-executable services, each outside this overlay image:
 * 0x801502D0 resolves a texture handle for the cue colour index, 0x801650B4
 * tests a two-byte cue entry, 0x8017E3D4 is the PsyQ rand generator, and
 * 0x801DE8C0 pushes one UI ring triple. */
u32 resolveTextHandle(u32 arg0); /* @source 0x801502D0 */
s32 addGroupedEntryQuantity(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x801650B4 */
int rand(void);
void func_801DE8C0(u8 arg0, u8 arg1, u32 arg2);

/* Equipment object name copy of this overlay at 0x801EEF98. */
void textCopyObjectName(s32 item_index, s32 item_type);

/* @source 0x801EECDC
 * @behavior Overlay step handler: reads the acting battler byte 0x80146374
 *           and the battle target selector 0x80146384, subtracts the halfword
 *           at 0x80145F28 scaled by 0x140 from the halfword at row offset
 *           0x10 of the 0x118-byte record at 0x801EB6C8 selected by selector
 *           minus three, and maps that signed difference to a threshold band
 *           from 0xC down to 4. It indexes the record byte at offset 0x02 and
 *           the signed overlay weight table tableChanceWeight to form weight
 *           times threshold, then rolls rand() & 0xFF against that product.
 *           When the roll succeeds it reads the record halfword at offset
 *           0x00; a nonzero halfword is tested through
 *           addGroupedEntryQuantity(high byte, low byte, 1, 0) and, on a nonzero answer,
 *           copies the equipment object name with textCopyObjectName(low byte,
 *           high byte), resolves texture handle 0x38 through resolveTextHandle and
 *           pushes the ring triple func_801DE8C0(1, 0xFF, handle), clears
 *           record byte offset 0x02 and halfword offset 0x00, and otherwise
 *           resolves handle 0x39; a zero record halfword resolves handle 0x3A.
 *           When the roll fails it resolves handle 0x39 if record byte offset
 *           0x02 is nonzero and 0x3A otherwise. Every path pushes the resolved
 *           handle triple and then increments work byte 1 through the
 *           scratchpad cell 0x1F800044.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateRollChanceCue(void) {
  s32 value;
  s32 threshold;
  s32 high;

  value = *(u16 *)(partyRankingValueTable + actingBattlerIndexState * 0x140) -
          enemyDropItemTable[D_80146384 - 3].unk_10;
  threshold = 0xC;
  if (value < 0x31) {
    threshold = 0xB;
  }
  if (value < 0x1D) {
    threshold = 0xA;
  }
  if (value < 0x13) {
    threshold = 9;
  }
  if (value < 9) {
    threshold = 8;
  }
  if (value < -0xA) {
    threshold = 7;
  }
  if (value < -0x14) {
    threshold = 6;
  }
  if (value < -0x1E) {
    threshold = 5;
  }
  if (value < -0x32) {
    threshold = 4;
  }
  value = enemyDropItemTable[D_80146384 - 3].unk_02;
  value = tableChanceWeight[value] * threshold;
  if (value > (rand() & 0xFF)) {
    value = enemyDropItemTable[D_80146384 - 3].unk_00;
    if (value != 0) {
      high = value >> 8;
      if (addGroupedEntryQuantity(high, (u8)value, 1, 0)) {
        textCopyObjectName(value & 0xFF, high & 0xFF);
        func_801DE8C0(1, 0xFF, resolveTextHandle(0x38));
        enemyDropItemTable[D_80146384 - 3].unk_02 = 0;
        enemyDropItemTable[D_80146384 - 3].unk_00 = 0;
      } else {
        func_801DE8C0(1, 0xFF, resolveTextHandle(0x39));
      }
    } else {
      func_801DE8C0(1, 0xFF, resolveTextHandle(0x3A));
    }
  } else {
    if (enemyDropItemTable[D_80146384 - 3].unk_02 != 0) {
      func_801DE8C0(1, 0xFF, resolveTextHandle(0x39));
    } else {
      func_801DE8C0(1, 0xFF, resolveTextHandle(0x3A));
    }
  }
  g_battle_work[1]++;
}
