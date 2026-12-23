#include "bof3/world/area03213_internal.h"

/* @source 0x801F30EC
 * @behavior Stores the slot identifier returned by func_8015CA48 at offset 3 of
 * the scratch cursor record published at 0x1F800044 and returns when that byte
 * is 0xFF. Otherwise it marks the 0x98-byte work record of 0x80146888 that the
 * byte selects as live, asks func_8015CA48 for a second identifier and stores it
 * at cursor offset 4; when that second byte is 0xFF the first record is released
 * and the function returns. Otherwise it marks the second record live, activates
 * both records through func_801A4D54 with the local 0x801F3F8C data script while
 * publishing the selected slot index at 0x1F800000, restores the previously
 * published cursor, spreads the two records' 0x34/0x38 accumulators by
 * -0x1000/+0x1000, sets their 0x20 flag bit, clears their 0x5C byte, submits both
 * through submitPositionEffect with the 0xF mask, and finally sets cursor byte 9 to 4
 * and cursor byte 1 to 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateArmEffectPair(void) {
  u8 unused[8];
  u32 offset;
  u32 firstOffset;
  s32 accum;
  u8 value;
  u8* cursor;
  u8* pair;
  u16* slot;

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
  func_801A4D54(&effectPairScriptTable);
  *slot = cursor[4];
  func_801A4D54(&effectPairScriptTable);
  scratchpadWorkPointer = cursor;

  offset = cursor[3] * 0x98;
  accum = *(s32*)(workRecordTable + offset + 0x34);
  accum -= 0x1000;
  *(s32*)(workRecordTable + offset + 0x34) = accum;
  offset = cursor[3] * 0x98;
  accum = *(s32*)(workRecordTable + offset + 0x38);
  accum += 0x1000;
  *(s32*)(workRecordTable + offset + 0x38) = accum;
  offset = cursor[4] * 0x98;
  accum = *(s32*)(workRecordTable + offset + 0x34);
  accum += 0x1000;
  *(s32*)(workRecordTable + offset + 0x34) = accum;
  offset = cursor[4] * 0x98;
  accum = *(s32*)(workRecordTable + offset + 0x38);
  accum -= 0x1000;
  *(s32*)(workRecordTable + offset + 0x38) = accum;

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
  workRecordTable[offset + 0x5C] = 0;
  workRecordTable[firstOffset + 0x5C] = 0;

  submitPositionEffect(workRecordTable + cursor[3] * 0x98, 0xF, 0, 0, 1);
  submitPositionEffect(workRecordTable + cursor[4] * 0x98, 0, 0, 0xF, 1);

  scratchpadWorkPointer[9] = 4;
  scratchpadWorkPointer[1] = 1;
}
