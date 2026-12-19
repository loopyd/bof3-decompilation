#include "bof3/bof3.h"

/* 0x140-byte local work record image, used only to carry the whole-record
 * copy of the selected record onto record 0. The original copies the span as
 * twenty iterations of four words each (lw/sw at offsets 0, 4, 8 and 0xC
 * with both pointers advancing by 0x10), the block move the compiler emits
 * for an aggregate assignment of this size. */
typedef struct {
  u32 words[0x50];
} BmagicBattleWorkRecord140;

/* Scratchpad work-object pointer cell, already bound by this target's map row
 * g_battle_work = 0x1F800044. Each access re-materialises the cell address
 * with its own lui/lw pair, which is what the original emits before the
 * selected-record publication and after the pending-bit helper call. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Signed main-RAM words installed as the work-object target pair at record
 * offsets 0x34 and 0x38 and passed to the distance helper below, exactly as
 * the exact sibling copyTargetDistancePointer declares them. */
extern s32 workPositionXState; /* @source 0x80143F24 @kind unknown */
extern s32 workPositionYState; /* @source 0x80143F28 @kind unknown */

/* EMI stream hint byte in main RAM, outside this overlay's image; the exact
 * siblings openFormHintSlot and decrementHintHintFamily name the same cell.
 * It indexes the three-byte rows of the 0x80181B34 table. */
extern u8 D_80145024; /* @source 0x80145024 @kind unknown */

/* Local work-record table in main RAM, 0x140 bytes per record, and its flat
 * per-record views at the same stride: byte 0 of each record is the active
 * bit 1, offsets +0x08 and +0x27 are sampled bytes, and the words at +0x34,
 * +0x38 and the signed halfword at +0x3E are the target pair and its
 * distance. The original reaches every one with its own symbol-plus-offset
 * form, so each keeps its own flat binding. */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind table */
extern u8 D_80145E95; /* @source 0x80145E95 @kind data */
extern u8 recordGameModeTable[]; /* @source 0x80145E98 @kind data */
extern u8 recordColorRowState[]; /* @source 0x80145EB7 @kind data */
extern u8 recordPosXTable[]; /* @source 0x80145EBE @kind data */
extern u8 recordPosYTable[]; /* @source 0x80145EC0 @kind data */
extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */
extern s16 sharedPositionDistanceState; /* @source 0x80145ECE @kind data */
extern u8 workRecordField79Table[]; /* @source 0x80145F09 @kind data */
extern u8 partyStatusFlagsTable[]; /* @source 0x80145F10 @kind data */

/* Shared battle state cells in main RAM, outside this overlay's image. The
 * active channel bases 0x80145FD0 and 0x80146110 and the selected record index
 * 0x80146374 are cleared, the local battler count 0x801462F0 is folded into
 * 0x801463CF before being reset to 1, the party counter 0x801462F1 is set to
 * 1, and the shared halfword 0x801462E8 is updated with bit 0x8000 raised and
 * bit 0x4000 cleared. */
extern u8 D_80145FD0; /* @source 0x80145FD0 @kind data */
extern u8 D_80146110; /* @source 0x80146110 @kind data */
extern u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */
extern u8 D_801462EC; /* @source 0x801462EC @kind unknown */
extern u8 D_801462F1; /* @source 0x801462F1 @kind unknown */
extern u8 localBattlerCount; /* @source 0x801462F0 @kind unknown */
extern u8 actingBattlerIndexState; /* @source 0x80146374 @kind unknown */
extern u8 D_801463B9; /* @source 0x801463B9 @kind unknown */
extern u8 D_801463CF; /* @source 0x801463CF @kind data */

/* Battle UI record block in main RAM, outside this overlay's image: twelve
 * 0x24-byte rows starting at 0x80148332, plus the shared halfword 0x80148358
 * and the local battler count byte at 0x8014835E. The original reaches each
 * row field through its own flat symbol plus the row offset a1. */
extern u8 uiWorkRowState[]; /* @source 0x80148332 @kind data */
extern u8 uiOwnerModeState[]; /* @source 0x80148333 @kind data */
extern u8 panelBaseXState[]; /* @source 0x80148334 @kind data */
extern u8 panelBaseYState[]; /* @source 0x80148336 @kind data */
extern u8 D_80148338[]; /* @source 0x80148338 @kind data */
extern u8 D_80148339[]; /* @source 0x80148339 @kind data */
extern u8 selectedBankIndexState[]; /* @source 0x8014833A @kind data */
extern u16 listPanelXState; /* @source 0x80148358 @kind data */
extern u8 listPanelColumnState; /* @source 0x8014835E @kind data */

/* Shared tables and output cells in main RAM, outside this overlay's image:
 * the three-byte-row table at 0x80181B34, the signed-byte pair at
 * 0x801EAEA4, the per-record class tables at 0x801EB0B0 and 0x801EB0B1, the
 * parallel byte table 0x801EBF47, the per-record state byte at 0x801EC039
 * and word at 0x801EC044, and the three target-pair output cells at
 * 0x801EC364, 0x801EC368 and 0x801EC36C. */
extern u8 D_80181B34[]; /* @source 0x80181B34 @kind table */
extern u8 D_801EAEA4[]; /* @source 0x801EAEA4 @kind data */
extern u8 D_801EB0B0[]; /* @source 0x801EB0B0 @kind data */
extern u8 D_801EB0B1[]; /* @source 0x801EB0B1 @kind data */
extern u8 D_801EBF47[]; /* @source 0x801EBF47 @kind data */
extern u8 D_801EC039[]; /* @source 0x801EC039 @kind data */
extern u8 D_801EC044[]; /* @source 0x801EC044 @kind data */
extern u32 slotTargetXTable; /* @source 0x801EC364 @kind data */
extern u32 D_801EC368; /* @source 0x801EC368 @kind data */
extern u32 D_801EC36C; /* @source 0x801EC36C @kind data */

/* Shared main-executable helpers, all outside this overlay's image: 0x80196718
 * submits the record it is handed; 0x801DDFEC advances the ranked local
 * counter; 0x801DD14C clears the small action flags for one battler;
 * 0x801DE1B0 and 0x801DE190 clear and mark one battler bit of the pending
 * bitset; 0x8015477C answers the signed halfword distance of the target pair;
 * 0x801C1254 runs the shared icon-record transition; 0x80166C48 is the palette
 * helper; 0x801DDAB4 submits a halfword status; 0x80196B9C marks the palette
 * high bits; and 0x8014D8D4 selects the work sequence. The bare array index
 * argument of 0x801C1254 is the byte loaded from the row table. */
extern void submitBattleRecord(void *arg0); /* @source 0x80196718 */
extern void func_801DDFEC(u32 arg0); /* @source 0x801DDFEC */
extern void func_801DD14C(u8 arg0); /* @source 0x801DD14C */
extern void func_801DE1B0(u32 arg0); /* @source 0x801DE1B0 */
extern s16 sampleMapHeight(s32 arg0, s32 arg1); /* @source 0x8015477C */
extern void func_801DE190(u32 arg0); /* @source 0x801DE190 */
extern void func_801C1254(u8 arg0, u8 arg1); /* @source 0x801C1254 */
extern void func_80166C48(u8 *row, s32 mode); /* @source 0x80166C48 */
extern void func_801DDAB4(u16 status); /* @source 0x801DDAB4 */
extern void func_80196B9C(void); /* @source 0x80196B9C */
extern u32 func_8014D8D4(u8 arg0); /* @source 0x8014D8D4 */

/* @source 0x801EF484
 * @behavior Entry 3 of the five-entry work-byte-3 handler table at 0x801EEC24
 *           (0x801EEEA8, 0x801EEF24, 0x801EF388, 0x801EF484, 0x801EF2A0),
 *           after the readiness gate at 0x80162D00 answers nonzero. It walks
 *           the three 0x140-byte local work records: every record whose byte 0
 *           has bit 1 set is submitted through submitBattleRecord, its byte at
 *           0x80145EB7 is copied into the parallel 0x801EBF47 table, its
 *           0x801EC039 byte and 0x801EC044 word are cleared, and its ranking
 *           and action flags are updated through func_801DDFEC and
 *           func_801DD14C with the record index. It then clears the pending
 *           bit of the acting battler byte 0x80146374 through func_801DE1B0,
 *           copies the selected 0x140-byte record onto record 0, stores the
 *           target pair 0x80143F24/0x80143F28 into record 0 bytes 0x34/0x38
 *           and the distance answer of sampleMapHeight into its halfword 0x3E,
 *           copies the same pair and a shifted second distance answer into
 *           0x801EC364/0x801EC368/0x801EC36C, zeroes 0x80145FD0 and
 *           0x80146110, clears 0x80146374, folds the old local battler count
 *           into 0x801463CF, sets localBattlerCount and 0x801462F1 to 1 and
 *           raises bit 0x8000 of the shared halfword 0x801462E8. A second
 *           three-record walk fills the 0x24-byte rows of the 0x80148332 UI
 *           block for active records from the 0x80145E98/0x80145F09 class
 *           tables and the 0x801EB0B0/0x801EB0B1 signed bytes. It then sets
 *           0x80148358 to 0x70, copies localBattlerCount to 0x8014835E, clears
 *           bit 0x4000 of 0x801462E8, publishes the selected record at the
 *           scratchpad cell, marks its pending bit through func_801DE190 and
 *           clears bit 0x40 of its byte 0, runs the shared icon transition
 *           func_801C1254 from the 0x80181B34 row 0x80145024 * 3, the palette
 *           helper func_80166C48 and the status submit func_801DDAB4 on the
 *           selected record's 0x80145F10 halfword, marks the palette high bits
 *           with func_80196B9C, selects the work sequence through
 *           func_8014D8D4 with record byte 8 plus 4, restores the saved work
 *           object and increments its byte 3. The 0x28-byte frame keeps $ra at
 *           0x20 and four saved registers at 0x1C through 0x10; it takes no
 *           arguments, returns nothing and reads or writes no other state.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupBattleRecordStep(void) {
  u32 base;
  u32 stride;
  u32 index;
  u32 offset;
  u16 value;
  u32 b0;
  u8 i;
  u8 oldCount;
  u8 *saved;
  u8 *record;
  u8 *battler;

  if (func_80162D00() == 0) {
    return;
  }
  for (i = 0; i < 3; i++) {
    base = i * 0x140;
    if ((partyWorkRecordTable[base] & 1) != 0) {
      submitBattleRecord(&partyWorkRecordTable[base]);
      D_801EC039[base] = 0;
      *(u32 *)&D_801EC044[base] = 0;
      D_801EBF47[base] = recordColorRowState[base];
      func_801DDFEC(i);
      func_801DD14C(i);
    }
  }
  battler = &actingBattlerIndexState;
  func_801DE1B0(*battler);
  *(BmagicBattleWorkRecord140 *)&partyWorkRecordTable[0] =
      *(BmagicBattleWorkRecord140 *)&partyWorkRecordTable[(*battler) * 0x140];
  D_80145E95 = 0;
  sharedPositionXState = workPositionXState;
  sharedPositionYState = workPositionYState;
  sharedPositionDistanceState = sampleMapHeight(workPositionXState, workPositionYState);
  slotTargetXTable = workPositionXState;
  D_801EC368 = workPositionYState;
  D_801EC36C = (u32)sampleMapHeight(sharedPositionXState, sharedPositionYState) << 16;
  battleFlagsState |= 0x8000;
  oldCount = localBattlerCount;
  D_80145FD0 = 0;
  D_80146110 = 0;
  actingBattlerIndexState = 0;
  localBattlerCount = 1;
  D_801462F1 = 1;
  D_801463CF = oldCount;
  for (i = 0; i < 3; i++) {
    stride = i * 0x140;
    if ((partyWorkRecordTable[stride] & 1) != 0) {
      func_80158DB8((u8)(i + 0xD), 3);
      offset = (u32)(i + 0xD) * 36;
      do {
        uiWorkRowState[offset] = 5;
      } while (0);
      uiOwnerModeState[offset] = 0;
      *(u16 *)&panelBaseXState[offset] = (u16)(*(u16 *)&recordPosXTable[stride] +
                (s8)D_801EB0B0[(recordGameModeTable[stride] << 1) +
                               (workRecordField79Table[stride] << 3)] +
                (s8)D_801EAEA4[(D_801462EC & 0xFE) ^ 2]);
      do {
        b0 = (recordGameModeTable[stride] << 1) + (workRecordField79Table[stride] << 3);
        value = D_801EB0B1[b0];
        b0 = *(u16 *)&recordPosYTable[stride];
      } while (0);
      do {
        selectedBankIndexState[offset] = i;
        D_80148338[offset] = 0;
        D_80148339[offset] = 0;
      } while (0);
      b0 += (s8)value;
      b0 += 0xC;
      *(u16 *)&panelBaseYState[offset] = (u16)b0;
    }
  }
  listPanelXState = 0x70;
  listPanelColumnState = localBattlerCount;
  battleFlagsState &= 0xBFFF;
  index = actingBattlerIndexState;
  saved = g_battle_work;
  record = &partyWorkRecordTable[index * 0x140];
  g_battle_work = record;
  func_801DE190(record[5]);
  g_battle_work[0] &= 0xBF;
  func_801C1254(D_80181B34[D_80145024 * 3], 0);
  func_80166C48((u8 *)(0x80035600u + (g_battle_work[5] << 6)), D_801463B9);
  func_801DDAB4(*(u16 *)&partyStatusFlagsTable[actingBattlerIndexState * 0x140]);
  func_80196B9C();
  func_8014D8D4((u8)(g_battle_work[8] + 4));
  g_battle_work = saved;
  saved[3]++;
}
