#include "bof3/bof3.h"

/* Scratchpad pointer cell holding this overlay's work record. The original
 * reloads the cell for each probe point, for the record comparison and for the
 * action byte, so each access names the cell through this map symbol.
 * @source 0x1F800044 @kind bss
 */
extern u8* workRecordCursor1F800044;

/* Two interleaved byte tables of this overlay's own data run at 0x801F4D78:
 * the even bytes of the pair selected by work byte +0x06 times two are the
 * probe row's second coordinate in whole units, and the odd bytes are the
 * action value handed to the shared action requester.
 * @source 0x801F4D78 @kind data
 */
extern u8 D_801F4D78[];
/* @source 0x801F4D79 @kind data */
extern u8 D_801F4D79[];

/* Octant byte and gate byte of the 0x140-byte-stride work record array of the
 * main executable, indexed by the record number the position probe answers.
 * @source 0x80145E98 @kind table
 */
extern u8 recordGameModeTable[];
/* @source 0x80145E91 @kind table */
extern u8 workRecordGateTable[];

/* Position word of the 0x140-byte-stride main-image work record the probed
 * point is compared against.
 * @source 0x80145EC8 @kind data
 */
extern s32 sharedPositionYState[];

/* World flag halfword and front-end phase byte of the shared main image; both
 * gates must be open before a probed record is touched.
 * @source 0x8014625A @kind data
 */
extern u16 D_8014625A;
/* @source 0x80143BB0 @kind unknown */
extern u8 D_80143BB0;

/* Position probe of the main executable: it answers the record number that
 * occupies the supplied 16.16 point pair, or 0xFF when that point is free.
 */
extern s32 func_801BE0C0(s32 arg0, s32 arg1, u8 arg2);
/* Action request of the main executable, called with the table's action value
 * for the answered record.
 */
extern void func_8015C214(u8 arg0, s32 arg1);

/* @source 0x801F2EC0
 * @behavior Record update of this overlay's map-row setup. It walks ten
 *           points along one row: for i from 0 to 9 it stores the point
 *           ((i + 0x61) << 16) | 0x8000 into work word +0x34 and the table byte
 *           selected by work byte +0x06 times two from 0x801F4D78, shifted
 *           left sixteen, into word +0x38, then probes that pair through the
 *           shared position probe 0x801BE0C0. The point is skipped when the
 *           probe answers 0xFF, while the world flag halfword 0x8014625A holds
 *           either bit 0x1000 or bit 0x0400, or while the front-end phase byte
 *           0x80143BB0 is non-zero. Otherwise it forms the record byte offset
 *           from the answered record number ((answer << 2) + answer) << 6,
 *           subtracts the record position word at 0x80145EC8 from the probe
 *           point's second word and stores 5 into octant byte recordGameModeTable of
 *           that record when the probe word is larger, 1 otherwise. When gate
 *           byte workRecordGateTable of the same record reads 1 it requests the action
 *           from odd table 0x801F4D79 selected by work byte +0x06 through
 *           0x8015C214 for the answered record. Takes no arguments, returns
 *           nothing and keeps a 0x20-byte frame with $ra at +0x18 and $s0/$s1
 *           below it.
 * @status exact
 * @match 100.00
 * @residual none
 */
void probeRowFoundOctants(void) {
  u8 i;
  u8* work;
  s32 point;
  s32 target;
  s32 off;
  s32 value;

  for (i = 0; i < 10; i++) {
    work = workRecordCursor1F800044;
    FIELD_REF(s32, work, 0x34) = ((i + 0x61) << 16) | 0x8000;
    point = D_801F4D78[work[0x06] * 2] << 16;
    FIELD_REF(s32, work, 0x38) = point;
    target = func_801BE0C0(FIELD_REF(s32, work, 0x34), point, 0);
    if ((u8)target == 0xFF) {
      continue;
    }
    if ((D_8014625A & 0x1400) != 0) {
      continue;
    }
    if (D_80143BB0 != 0) {
      continue;
    }
    off = (((u8)target << 2) + (u8)target) << 6;
    value = FIELD_REF(s32, workRecordCursor1F800044, 0x38) -
            FIELD_REF(s32, sharedPositionYState, off);
    if (value <= 0) {
      recordGameModeTable[off] = 1;
    } else {
      recordGameModeTable[off] = 5;
    }
    if (workRecordGateTable[(((u8)target << 2) + (u8)target) << 6] == 1) {
      func_8015C214((u8)target,
                    D_801F4D79[workRecordCursor1F800044[6] * 2]);
    }
  }
}
