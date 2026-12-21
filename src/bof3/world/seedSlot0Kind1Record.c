#include "bof3/bof3.h"

extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind unknown */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern u8 D_80144F5A; /* @source 0x80144F5A @kind unknown */
extern s16 recordPosXTable; /* @source 0x80145EBE @kind unknown */
extern s16 recordPosYTable; /* @source 0x80145EC0 @kind unknown */
extern u8 D_801F464C[]; /* @source 0x801F464C @kind table */

/* Shared front-end record allocator and seeder at 0x8015CB18: takes the next
 * free 0x74-byte record index from findFreeRecord and fills record byte +0 = 1,
 * byte +5 = 6, byte +6 = arg0, word +0x0C = (s8)arg1, word +0x10 = (s8)arg2,
 * halfword +0x2E = arg3 and halfword +0x30 = arg4 before returning that index,
 * or returns 0xFF without touching the table when it is full.
 */
u8 seedFrontendRecord(s32 arg0, s32 arg1, u8 arg2, s16 arg3, s16 arg4); /* @source 0x8015CB18 */

/* @source 0x801F42A4
 * @behavior Publishes the shared work base partyWorkRecordTable as the scratchpad work
 *           cursor at 0x1F800044 and then seeds one front-end record of kind 1
 *           through the shared allocator/seeder seedFrontendRecord with word +0x0C =
 *           0, word +0x10 = the mode-indexed byte of this payload's second mode
 *           table at 0x801F464C and halfwords +0x2E/+0x30 =
 *           recordPosXTable/recordPosYTable; unless the call reports 0xFF the returned
 *           record index is stored in work byte +0x0B. Takes no arguments and
 *           returns nothing. No jal reaches this address: its only in-image
 *           reference is the code-pointer word at 0x801F5284 in this payload's
 *           growthStepHandlers textbin blob, where it sits between the kind-3 publisher
 *           0x801F4224 and 0x801F4324 in that handler run.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: this 0x80-byte body is instruction
 * identical to the exact sibling
 * publishWorkBaseAndSeedFrontEndRecordKind1FromModeTableWorld03Area11813_801F4B88
 * at 0x801F4B88 in emi/world03/area118/13 - the two shipped ranges differ in
 * exactly one word, the `lbu` displacement 0x464C here against 0x51B8 there,
 * which is this payload's own mode table - so its statement order, operand
 * forms, offset spelling and declaration style are taken from that sibling and
 * from the kind-3 family source
 * publishBaseSeedEnd
 * in this same payload, which shares this function's work base, party-id byte
 * and forwarded halfwords and differs in the record kind 3 against 1 and in
 * reading the first mode table 0x801F4644 against 0x801F464C here. The blob at
 * 0x801F4624 opens with the eight-entry code-pointer run of the area state
 * handlers, and 0x801F4644/0x801F464C/0x801F4654 are the three eight-byte mode
 * tables that follow it, so 0x801F464C is the second of the three. Nothing was
 * cloned: the discriminating immediate differs, so the sibling is shape
 * evidence only. The scratchpad cell is re-read after the call, so the index
 * lands in the record the callee saw rather than in the u8* copy published
 * before it.
 */
void seedSlot0Kind1Record(
    void) {
  u8 result;

  scratchpadWorkPointer = partyWorkRecordTable;
  result = seedFrontendRecord(1, 0, D_801F464C[D_80144F5A], recordPosXTable, recordPosYTable);
  if (result != 0xFF) {
    scratchpadWorkPointer[0xB] = result;
  }
}
