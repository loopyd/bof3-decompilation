#include "bof3/bof3.h"

extern u8 D_80181B16;
extern u8 fieldRecordFlagTable[]; /* @source 0x8014496F */

void func_801C1400(u32 arg0);
void tearEffectById(s32 arg0); /* @source 0x801C187C */

/* @source 0x801FD298
 * @behavior Overlay handler reached only indirectly (no in-image `jal` targets
 * it): it reads the shared scenario record index byte D_80181B16, scales it by
 * 0xA4 to the row offset of the shared 0xA4-byte record table at 0x8014496F,
 * sets bit 0 of that row's byte field at offset 0 (the table label sits on the
 * field, so the access is fieldRecordFlagTable[offset]) and leaves every other bit
 * intact, then calls the helper at 0x801C1400 with the constant argument 0 and
 * the per-id helper tearEffectById with the constants 5, 1 and 6 in that order.
 * It takes no arguments and returns nothing; the 0x18-byte frame only keeps $ra
 * across the four calls and every constant is materialised in the delay slot of
 * its own call. The 0xA4 scale is expanded from the index byte as shift/add
 * steps (`sll 2`, `addu`, `sll 3`, `addu`, `sll 2` on the 0x74-style row
 * arithmetic of the same table family). Its 116 bytes were written from the
 * index-table statement shape of the exact siblings stateIndexedFlagCount
 * (0x801FE6DC) and stateIndexedBitsTwice (0x801FE1C0), which share the
 * `fieldRecordFlagTable[offset]` row spelling and the 0xA4 row stride, with this span's
 * own index cell, OR-1 update and four helper ids read from its bytes. The name
 * is this target's existing map row for the address.
 * @status exact
 * @match 100.00
 * @residual none
 */
void markIndexedRecord(void) {
  s32 offset;

  offset = D_80181B16 * 0xA4;
  fieldRecordFlagTable[offset] = fieldRecordFlagTable[offset] | 1;
  func_801C1400(0);
  tearEffectById(5);
  tearEffectById(1);
  tearEffectById(6);
}
