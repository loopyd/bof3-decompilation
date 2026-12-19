#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, already bound by this target's map row
 * g_battle_work = 0x1F800044. Each access re-materialises the cell address
 * with its own lui/lw pair, which is what the original emits before the
 * publication store and after the submission helper call. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle global halfword in main RAM, outside this overlay's image.
 * The original loads it once, tests bit 0x4000 and, when the battle selection
 * byte matches 0x801463CA, stores back the word with that bit cleared. */
extern u16 battleFlagsState; /* @source 0x801462E8 @kind unknown */

/* Battle selection byte in main RAM, outside this overlay's image. The
 * original reloads it for the compare arm, the record index and each later
 * table lookup, after the intervening calls and stores. */
extern u8 flaggedActorIndexState; /* @source 0x801463CA @kind unknown */
extern u8 actingBattlerIndexState; /* @source 0x80146374 @kind unknown */

/* Local work-record table in main RAM, 0x140 bytes per record, selected by
 * the battle selection byte 0x80146374 exactly as the exact siblings on this
 * target publish it; byte 0x27 of the selected record is copied to the
 * parallel D_801EBF47 byte table below. */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind table */
extern u8 recordColorRowState[]; /* @source 0x80145EB7 @kind data */
extern u8 partyStatusFlagsTable[]; /* @source 0x80145F10 @kind data */
extern u8 D_801EBF47[]; /* @source 0x801EBF47 @kind data */

/* Shared battle byte in main RAM, outside this overlay's image: the palette
 * helper receives it as its second argument. */
extern u8 D_801463B9; /* @source 0x801463B9 @kind unknown */

/* Shared main-executable helpers, all outside this overlay's image: 0x80196718
 * submits the work record it is handed (the exact sibling
 * stateCountersSubmitRecord calls it with the same single record pointer),
 * 0x80166C48 is the palette helper the plchar lifts call with a row pointer and
 * a mode byte, 0x801DDAB4 submits a halfword status, 0x80196B9C marks the
 * palette high bits, and 0x8014D8D4 selects the work sequence. */
extern void submitBattleRecord(void *arg0); /* @source 0x80196718 */
extern void func_80166C48(u8 *row, s32 mode); /* @source 0x80166C48 */
extern void func_801DDAB4(u16 status); /* @source 0x801DDAB4 */
extern void func_80196B9C(void); /* @source 0x80196B9C */
extern u32 func_8014D8D4(u8 arg0); /* @source 0x8014D8D4 */

/* @source 0x801EF138
 * @behavior Entry 3 of the five-entry work-byte-3 handler table at 0x801EEC10
 *           (0x801EEEA8, 0x801EEF24, 0x801EF070, 0x801EF138, 0x801EF2A0),
 *           after the readiness gate at 0x80162D00 answers nonzero. It clears
 *           bit 0x4000 of the shared battle halfword 0x801462E8 when the
 *           selection byte 0x801463CA equals the acting battler byte
 *           0x80146374, saves the scratchpad work-object pointer cell
 *           0x1F800044 and publishes the 0x140-byte-stride local work record
 *           partyWorkRecordTable + battler * 0x140 there. It submits that record through
 *           submitBattleRecord, copies the record byte at 0x80145EB7 into the
 *           parallel 0x801EBF47 table at the same stride, invokes the palette
 *           helper func_80166C48 with the row at 0x80035600 + work byte 5 * 0x40
 *           and the mode byte 0x801463B9, submits the selected record's
 *           halfword at 0x80145F10 through func_801DDAB4, marks the palette
 *           high bits with func_80196B9C, and selects the work sequence through
 *           func_8014D8D4 with the published record byte 8 plus 4. It then
 *           restores the previously published work object and increments that
 *           object's byte 3, the handler index of the work-byte-3 tables. The
 *           0x20-byte frame keeps $ra at 0x18 and the two saved cell bases at
 *           0x14 and 0x10; it takes no arguments, returns nothing and reads or
 *           writes no other state.
 * @status exact
 * @match 100.00
 * @residual none
 */
void submitSelectedRecordStep(void) {
  u16 *flags;
  u8 *saved;
  u8 *record;
  u8 *battler;
  u8 index;

  if (func_80162D00() == 0) {
    return;
  }
  flags = &battleFlagsState;
  if ((*flags & 0x4000) != 0 && flaggedActorIndexState == actingBattlerIndexState) {
    *flags &= 0xBFFF;
  }
  battler = &actingBattlerIndexState;
  index = *battler;
  saved = g_battle_work;
  record = &partyWorkRecordTable[index * 0x140];
  g_battle_work = record;
  submitBattleRecord(record);
  D_801EBF47[(*battler) * 0x140] = recordColorRowState[(*battler) * 0x140];
  func_80166C48((u8 *)(0x80035600u + (g_battle_work[5] << 6)), D_801463B9);
  func_801DDAB4(*(u16 *)&partyStatusFlagsTable[(*battler) * 0x140]);
  func_80196B9C();
  func_8014D8D4((u8)(g_battle_work[8] + 4));
  g_battle_work = saved;
  saved[3]++;
}
