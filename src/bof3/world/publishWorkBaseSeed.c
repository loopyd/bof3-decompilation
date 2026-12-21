#include "bof3/bof3.h"

extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind unknown */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind unknown */
extern u8 D_80144F5A; /* @source 0x80144F5A @kind unknown */
extern s16 recordPosXTable; /* @source 0x80145EBE @kind unknown */
extern s16 recordPosYTable; /* @source 0x80145EC0 @kind unknown */
extern u8 partyModeTable[]; /* @source 0x801F2DD4 @kind table */

/* Shared front-end record allocator and seeder at 0x8015CB18: takes the next
 * free 0x74-byte record index from findFreeRecord and fills record byte +0 = 1,
 * byte +5 = 6, byte +6 = arg0, word +0x0C = (s8)arg1, word +0x10 = (s8)arg2,
 * halfword +0x2E = arg3 and halfword +0x30 = arg4 before returning that index,
 * or returns 0xFF without touching the table when it is full.
 */
u8 seedFrontendRecord(s32 arg0, s32 arg1, u8 arg2, s16 arg3, s16 arg4); /* @source 0x8015CB18 */

/* @source 0x801F2CEC
 * @behavior Publishes the shared work base partyWorkRecordTable as the scratchpad work
 *           cursor at 0x1F800044 and then seeds one front-end record of kind 3
 *           through the shared allocator/seeder seedFrontendRecord with word +0x0C =
 *           0, word +0x10 = the mode-indexed byte of this payload's byte table
 *           at 0x801F2DD4 and halfwords +0x2E/+0x30 = recordPosXTable/recordPosYTable;
 *           unless the call reports 0xFF the returned record index is stored in
 *           work byte +0x0B. Takes no arguments and returns nothing. The word at
 *           0x801F3778 inside this payload's partyModeTable textbin holds this
 *           address, so the function is one entry of that code-pointer run and
 *           is entered from outside its own payload rather than through a jal.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: this body is instruction-identical to
 * the exact sibling publishWorkBaseAndSeedFrontEndRecordFromModeTableWorld02Area07714_801F5AAC
 * at 0x801F5AAC in emi/world02/area077/14 - the two shipped 0x80-byte ranges
 * differ in exactly one word, the `lbu` displacement 0x2DD4 here against 0x6B28
 * there, which is this payload's own mode table - so its statement order, operand
 * forms and declaration style are taken from that sibling and only this
 * function's literals, passed constants and symbol bindings are written here.
 * The scratchpad cell is re-read after the call, so the index lands in the record
 * the callee saw rather than in the u8* copy published before it.
 */
void publishWorkBaseSeed(
    void) {
  u8 result;

  scratchpadWorkPointer = partyWorkRecordTable;
  result = seedFrontendRecord(3, 0, partyModeTable[D_80144F5A], recordPosXTable, recordPosYTable);
  if (result != 0xFF) {
    scratchpadWorkPointer[0xB] = result;
  }
}
