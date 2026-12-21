#include "bof3/bof3.h"

extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 @kind unknown */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind unknown */
extern u8 D_80144F5A; /* @source 0x80144F5A @kind unknown */
extern s16 recordPosXTable; /* @source 0x80145EBE @kind unknown */
extern s16 recordPosYTable; /* @source 0x80145EC0 @kind unknown */
extern u8 D_801F6B28[]; /* @source 0x801F6B28 @kind table */

/* Shared front-end record allocator and seeder at 0x8015CB18: takes the next
 * free 0x74-byte record index from findFreeRecord and fills record byte +0 = 1,
 * byte +5 = 6, byte +6 = arg0, word +0x0C = (s8)arg1, word +0x10 = (s8)arg2,
 * halfword +0x2E = arg3 and halfword +0x30 = arg4 before returning that index,
 * or returns 0xFF without touching the table when it is full. The scenario
 * overlay seeder at 0x801FCD14 writes the same record fields directly, which
 * cross-checks this role.
 */
u8 seedFrontendRecord(s32 arg0, s32 arg1, u8 arg2, s16 arg3, s16 arg4); /* @source 0x8015CB18 */

/* @source 0x801F5AAC
 * @behavior Publishes the shared work base partyWorkRecordTable as the scratchpad work
 *           cursor at 0x1F800044 and then seeds one front-end record through
 *           the shared allocator/seeder seedFrontendRecord with record kind 3,
 *           word +0x0C = 0, word +0x10 = D_801F6B28[D_80144F5A] and halfwords
 *           +0x2E/+0x30 = recordPosXTable/recordPosYTable; unless the call reports 0xFF
 *           the returned record index is stored in work byte +0x0B. Takes no
 *           arguments and returns nothing. The handler table row neighbour at
 *           0x801F5B2C holds the same body with kind 4 and the 0x801F6B30 table
 *           row, and the byte at 0x801F6B28 sits in the stateHandlerData textbin
 *           blob of this payload.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: the seed follows the exact sibling
 * func_801F32B8 at 0x801F32B8 in emi/world00/area026/13, which differs only in
 * the record-kind literal and the mode-byte table address. The scratchpad cell
 * is re-read after the call, so the index lands in the record the callee saw
 * rather than in the u8* copy published before it.
 */
void publishBaseSeedFront(
    void) {
  u8 result;

  scratchpadWorkPointer = partyWorkRecordTable;
  result = seedFrontendRecord(3, 0, D_801F6B28[D_80144F5A], recordPosXTable, recordPosYTable);
  if (result != 0xFF) {
    scratchpadWorkPointer[0xB] = result;
  }
}
