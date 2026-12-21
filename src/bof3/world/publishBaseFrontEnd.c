#include "bof3/bof3.h"

extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind unknown */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind bss */
extern u8 D_80144F5A; /* @source 0x80144F5A @kind unknown */
extern s16 recordPosXTable; /* @source 0x80145EBE @kind unknown */
extern s16 recordPosYTable; /* @source 0x80145EC0 @kind unknown */
extern u8 partyOffsetPairTable[]; /* @source 0x801F51B8 @kind table */

/* Shared front-end record allocator and seeder at 0x8015CB18: takes the next
 * free 0x74-byte record index from findFreeRecord and fills record byte +0 = 1,
 * byte +5 = 6, byte +6 = arg0, word +0x0C = (s8)arg1, word +0x10 = (s8)arg2,
 * halfword +0x2E = arg3 and halfword +0x30 = arg4 before returning that index,
 * or returns 0xFF without touching the table when it is full.
 */
u8 seedFrontendRecord(s32 arg0, s32 arg1, u8 arg2, s16 arg3, s16 arg4); /* @source 0x8015CB18 */

/* @source 0x801F4B88
 * @behavior Publishes the shared work base partyWorkRecordTable as the scratchpad work
 *           cursor at 0x1F800044 and then seeds one front-end record of kind 1
 *           through the shared allocator/seeder seedFrontendRecord with word +0x0C =
 *           0, word +0x10 = the mode-indexed byte of this payload's byte table
 *           at 0x801F51B8 and halfwords +0x2E/+0x30 =
 *           recordPosXTable/recordPosYTable; unless the call reports 0xFF the returned
 *           record index is stored in work byte +0x0B, the byte the byte-2
 *           handlers of this overlay read as their flag-number index. Takes no
 *           arguments and returns nothing. No jal reaches this address: its only
 *           in-image reference is the code-pointer word at 0x801F5990 in this
 *           payload's tableColourRamp textbin blob, where it follows the three data
 *           pointers 0x801F595C/0x801F5968/0x801F5974 and directly precedes the
 *           six-byte bounds records starting at 0x801F5994.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: this 0x80-byte body is instruction
 * identical to the exact sibling func_801F32B8 at 0x801F32B8 in
 * emi/world00/area026/13 - the two ranges differ in exactly one word, the `lbu`
 * displacement 0x51B8 here against 0x4CE0 there, which is this payload's own
 * mode table - so its statement order, operand forms and declaration style are
 * taken from that sibling and the kind-1 family source
 * publishWorkBaseAndSeedFrontEndRecordKind1FromModeTableWorld02Area07714_801F5F84;
 * only this function's literals, passed constants and symbol bindings are
 * written here. The scratchpad cell is re-read after the call, so the index
 * lands in the record the callee saw rather than in the published copy.
 */
void publishBaseFrontEnd(
    void) {
  u8 result;

  scratchpadWorkPointer = partyWorkRecordTable;
  result = seedFrontendRecord(1, 0, partyOffsetPairTable[D_80144F5A], recordPosXTable, recordPosYTable);
  if (result != 0xFF) {
    scratchpadWorkPointer[0xB] = result;
  }
}
