#include "bof3/bof3.h"

extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind unknown */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind unknown */
extern u8 D_80144F5A; /* @source 0x80144F5A @kind unknown */
extern s16 recordPosXTable; /* @source 0x80145EBE @kind unknown */
extern s16 recordPosYTable; /* @source 0x80145EC0 @kind unknown */
extern u8 D_801F6B50[]; /* @source 0x801F6B50 @kind table */

/* Shared front-end record allocator and seeder at 0x8015CB18: takes the next
 * free 0x74-byte record index from findFreeRecord and fills record byte +0 = 1,
 * byte +5 = 6, byte +6 = arg0, word +0x0C = (s8)arg1, word +0x10 = (s8)arg2,
 * halfword +0x2E = arg3 and halfword +0x30 = arg4 before returning that index,
 * or returns 0xFF without touching the table when it is full.
 */
u8 seedFrontendRecord(s32 arg0, s32 arg1, u8 arg2, s16 arg3, s16 arg4); /* @source 0x8015CB18 */

/* @source 0x801F5F84
 * @behavior Publishes the shared work base partyWorkRecordTable as the scratchpad work
 *           cursor at 0x1F800044 and then seeds one front-end record through
 *           the shared allocator/seeder seedFrontendRecord with record kind 1,
 *           word +0x0C = 0, word +0x10 = D_801F6B50[D_80144F5A] and halfwords
 *           +0x2E/+0x30 = recordPosXTable/recordPosYTable; unless the call reports 0xFF
 *           the returned record index is stored in work byte +0x0B. Takes no
 *           arguments and returns nothing. No jal reaches this address: its
 *           only in-image reference is the code-pointer word at 0x801F6AB8 in
 *           the state-pointer run of this payload's stateHandlerData textbin blob,
 *           which lists this overlay's handlers in address order, so the state
 *           dispatcher reaches it indirectly.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: this body is instruction-identical to
 * the exact sibling of this target at 0x801F5F04 except for the record-kind
 * literal (1 rather than 4) and the mode-table row base (0x801F6B50 rather
 * than the common 0x801F62EC row), the two words that differ in the shipped
 * bytes, so statement order, operand forms and declaration style are taken
 * from that sibling and only this function's own literals and table binding
 * are written from its bytes. The published work base, the party-id byte it
 * indexes the row with, the two forwarded +0x2E/+0x30 halfwords and the
 * scratchpad publish/re-read spelling are already identical to that sibling.
 * The row takes the family's FromModeTable wording because 0x801F6B50 has
 * exactly one reader in this payload, unlike the shared 0x801F62EC mode row.
 * It sits at byte offset 0x3F50 of the payload, 0x28 bytes before the end of
 * the stateHandlerData textbin run, so it is an interior table of that run and binds
 * at its own word. The scratchpad cell is re-read after the call, so the index
 * lands in the record the callee saw rather than in the u8* copy published
 * before it.
 */
void seedSlot0Kind1Record(
    void) {
  u8 result;

  scratchpadWorkPointer = partyWorkRecordTable;
  result = seedFrontendRecord(1, 0, D_801F6B50[D_80144F5A], recordPosXTable, recordPosYTable);
  if (result != 0xFF) {
    scratchpadWorkPointer[0xB] = result;
  }
}
