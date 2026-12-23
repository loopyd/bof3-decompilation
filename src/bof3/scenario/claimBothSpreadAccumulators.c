#include "bof3/bof3.h"

/* Scratchpad cursor cell every overlay step reads its work slot from, and the
 * scratchpad halfword that publishes the slot index being activated. */
extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern u16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* 0x98-byte work-slot array of the shared main-executable data segment. The
 * allocator at 0x8015CA48 hands out its free indices and reports 0xFF when none
 * is left. The 0x34 and 0x38 words and the 0x5C byte of one slot are addressed
 * through their own canonical labels so the compiler emits the original
 * per-access `lui %hi` / `addu $at,$at,index` / `%lo($at)` triple instead of one
 * shared base. */
extern u8 workRecordTable[]; /* @source 0x80146888 @kind data */
extern u8 scenarioBandBoundTable[]; /* @source 0x801468BC @kind data */
extern u8 D_801468C0[]; /* @source 0x801468C0 @kind data */
extern u8 D_801468E4[]; /* @source 0x801468E4 @kind data */

/* Template blob that the two activations of this overlay hand to the shared
 * activator; its role beyond being the activation template is unknown. */
extern u8 D_801FCF5C[]; /* @source 0x801FCF5C @kind unknown */

u8 func_8015CA48(void);
void func_801A4D54(void *arg0);
s32 submitPositionEffect(void *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4); /* @source 0x8019651C */

/* @source 0x801F754C
 * @behavior Entry 0 of the work-byte-1 handler table at 0x801FCF50; it selects
 * the pair of 0x98-byte work records this overlay activates. It asks the shared
 * slot allocator func_8015CA48 for a free identifier and stores it at cursor
 * byte 3 of the work object published at 0x1F800044, returning when that
 * identifier is 0xFF. Otherwise it marks the record the identifier scales as
 * live, asks func_8015CA48 for a second identifier at cursor byte 4, and when
 * that one is 0xFF releases the first record again and returns. With two
 * identifiers it marks the second record live, publishes each identifier as the
 * halfword at 0x1F800000 and hands both activations the local template at
 * 0x801FCF5C through func_801A4D54, republishing the work object at 0x1F800044,
 * spreads the two records' 0x34 and 0x38 accumulators by -0x1000/+0x1000, sets
 * their 0x20 flag bit, clears their 0x5C byte, submits both through
 * submitPositionEffect with the 0xF mask and mode 1, and finally sets cursor byte 9 to
 * 4 and cursor byte 1 to 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void claimBothSpreadAccumulators(void) {
  u8 unused[8];
  u32 offset, firstOffset;
  s32 accum;
  u8 value;
  u8 *cursor;
  u8 *pair;
  u16 *slot;

  scratchpadWorkPointer[3] = func_8015CA48();
  if (scratchpadWorkPointer[3] == 0xFF) {
    return;
  }

  offset = scratchpadWorkPointer[3] * 0x98;
  workRecordTable[offset] = 1;
  scratchpadWorkPointer[4] = func_8015CA48();
  if (scratchpadWorkPointer[4] == 0xFF) {
    offset = scratchpadWorkPointer[3] * 0x98;
    workRecordTable[offset] = 0;
    return;
  }

  offset = scratchpadWorkPointer[4] * 0x98;
  workRecordTable[offset] = 1;

  cursor = scratchpadWorkPointer;
  slot = &scratchpadTypeFlagsTable;

  *slot = cursor[3];
  func_801A4D54(&D_801FCF5C);
  *slot = cursor[4];
  func_801A4D54(&D_801FCF5C);
  scratchpadWorkPointer = cursor;

  offset = cursor[3] * 0x98;
  accum = *(s32 *)(scenarioBandBoundTable + offset);
  accum -= 0x1000;
  *(s32 *)(scenarioBandBoundTable + offset) = accum;
  offset = cursor[3] * 0x98;
  accum = *(s32 *)(D_801468C0 + offset);
  accum += 0x1000;
  *(s32 *)(D_801468C0 + offset) = accum;
  offset = cursor[4] * 0x98;
  accum = *(s32 *)(scenarioBandBoundTable + offset);
  accum += 0x1000;
  *(s32 *)(scenarioBandBoundTable + offset) = accum;
  offset = cursor[4] * 0x98;
  accum = *(s32 *)(D_801468C0 + offset);
  accum -= 0x1000;
  *(s32 *)(D_801468C0 + offset) = accum;

  offset = cursor[3] * 0x98;
  value = workRecordTable[offset];
  value |= 0x20;
  workRecordTable[offset] = value;
  offset = scratchpadWorkPointer[4] * 0x98;
  value = workRecordTable[offset];
  value |= 0x20;
  workRecordTable[offset] = value;

  pair = scratchpadWorkPointer;
  offset = pair[4] * 0x98;
  firstOffset = pair[3] * 0x98;
  D_801468E4[offset] = 0;
  D_801468E4[firstOffset] = 0;

  submitPositionEffect(workRecordTable + cursor[3] * 0x98, 0xF, 0, 0, 1);
  submitPositionEffect(workRecordTable + cursor[4] * 0x98, 0, 0, 0xF, 1);

  scratchpadWorkPointer[9] = 4;
  scratchpadWorkPointer[1] = 1;
}
