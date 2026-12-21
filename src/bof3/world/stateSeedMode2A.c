#include "bof3/bof3.h"

extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind unknown */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind unknown */
extern u8 D_80144F5A; /* @source 0x80144F5A @kind unknown */
extern s16 recordPosXTable; /* @source 0x80145EBE @kind unknown */
extern s16 recordPosYTable; /* @source 0x80145EC0 @kind unknown */
extern u8 stateHandlerData[]; /* @source 0x801F3504 @kind data */

/* Shared front-end record allocator and seeder at 0x8015CB18: takes the next
 * free 0x74-byte record index from findFreeRecord and fills record byte +0 = 1,
 * byte +5 = 6, byte +6 = arg0, word +0x0C = (s8)arg1, word +0x10 = (s8)arg2,
 * halfword +0x2E = arg3 and halfword +0x30 = arg4 before returning that index,
 * or returns 0xFF without touching the table when it is full.
 */
u8 seedFrontendRecord(s32 arg0, s32 arg1, u8 arg2, s16 arg3, s16 arg4); /* @source 0x8015CB18 */

/* @source 0x801F2ED0
 * @behavior Publishes the shared work base partyWorkRecordTable as the scratchpad work
 *           cursor at 0x1F800044 and then seeds one front-end record of kind 2
 *           through the shared allocator/seeder seedFrontendRecord with word +0x0C =
 *           0, word +0x10 = the mode-indexed byte of the table at 0x801F3504
 *           (indexed by the leading shared party-id byte D_80144F5A) and
 *           halfwords +0x2E/+0x30 = recordPosXTable/recordPosYTable; unless the call
 *           reports 0xFF the returned record index is stored in work byte
 *           +0x0B. Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: the 0x80-byte range is instruction
 * identical to the exact sibling
 * publishWorkBaseAndSeedFrontEndRecordKind2FromModeTableWorld02Area07714_801F5C00
 * at 0x801F5C00 in the World02/Area077 slot 14 payload (payload cmp of the two
 * spans: one differing word, the `lbu` displacement at +0x3C - 0x3504 here,
 * 0x6B38 there), so statement order, operand forms and declaration style are
 * taken from that sibling and only this function's own mode-table row is
 * written from its bytes. That row is the leading byte table of this payload's
 * own 0x801F3504 span, which the generated name spells as a function although
 * the original only ever loads from it as a table, so it binds as a u8 array at
 * its own address. The scratchpad cell is re-read after the call, so the index
 * lands in the record the callee saw rather than in the u8* copy published
 * before it.
 */
void stateSeedMode2A(
    void) {
  u8 result;

  scratchpadWorkPointer = partyWorkRecordTable;
  result = seedFrontendRecord(2, 0, stateHandlerData[D_80144F5A], recordPosXTable, recordPosYTable);
  if (result != 0xFF) {
    scratchpadWorkPointer[0xB] = result;
  }
}
