#include "bof3/world/area03004_internal.h"

/* @behavior AREA030 work-record entry step: it applies the entry halfword at 0x10 of the
 * areaScaleRecordTable scale record selected by work-record byte 0x06 through
 * applyMainLookupRecord, clears work bytes 0x24, 0x09 and 0x0B, sets work
 * bytes 0x48 to 2 and 0x29 to 5, seeds the record heading byte 0x92 with rand
 * & 3 raised to the scale record byte 0x1A and masked back to two bits,
 * derives the record x at 0x34 from the 0x140000 ceiling less the low nibble
 * of a random roll shifted 16, derives the record y at 0x38 from the 0x3E0000
 * ceiling less the heading times 0xC0000 and the same random term, seeds the
 * signed counter at 0x3E with the negated scale byte times 256 less rand & 7
 * times 32, clamps that counter against the map height sampled at the seeded
 * x/y pair (to -0x20 when it reads zero, otherwise up to the sampled height
 * when it sits below it), then sets work byte 0x08 to 4, clears the work word
 * at 0x14, selects active-work sequence 0 through selectActiveWorkSequence(0)
 * and advances the work handler byte 0x01.
 * @source 0x801DE5EC
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateEntryPoseCounter(void) {
  u8* yWork;
  u8* callWork;
  u8* clampWork;
  u32 scale;
  u32 heading;
  s32 base;
  s32 counter;
  s16 limit;
  s32 sampledHeight;

  /* One cursor variable per reload point: the cell is volatile, so each group
   * re-reads it exactly where the original does. Collapsing the three reads
   * into one variable emits a single load and loses the whole tail. */
  applyMainLookupRecord(areaScaleRecordTable[scratchpadWorkPointer[6]].entry_10);

  scratchpadWorkPointer[0x24] = 0;
  scratchpadWorkPointer[0x48] = 2;
  scratchpadWorkPointer[0x29] = 5;
  scratchpadWorkPointer[9] = 0;
  scratchpadWorkPointer[0xB] = 0;

  *(u8*)((u8*)workRecordCursorState + 0x92) = rand() & 3;

  scale = areaScaleRecordTable[scratchpadWorkPointer[6]].unk_1A;
  if (*(u8*)((u8*)workRecordCursorState + 0x92) < scale) {
    *(u8*)((u8*)workRecordCursorState + 0x92) = scale;
  }
  *(u8*)((u8*)workRecordCursorState + 0x92) &= 3;

  /* The x ceiling is materialized ahead of its rand call, so it rides in the
   * saved register the original keeps the y accumulator in. */
  base = 0x140000;
  {
    s32 xOffset;
    u8* xWork;
    u8* headingWork;
    xOffset = (rand() & 0xF) << 16;
    xWork = scratchpadWorkPointer;
    headingWork = (u8*)workRecordCursorState;
    *(s32*)(xWork + 0x34) = base - xOffset;
    heading = headingWork[0x92];
  }
  base = 0x3E0000;
  base -= heading * 3 << 18;
  base -= (rand() & 0xF) << 16;
  yWork = scratchpadWorkPointer;
  *(s32*)(yWork + 0x38) = base;

  /* Sign-extended scale byte, negated and scaled: the -base >> 16 pair is the
   * original's negate-then-shift of the byte placed in the high half. */
  base = -(areaScaleRecordTable[yWork[6]].unk_1A << 24);
  counter = (base >> 16) - ((rand() & 7) << 5);

  callWork = scratchpadWorkPointer;
  *(s16*)(callWork + 0x3E) = counter;
  sampledHeight = sampleMapHeight(*(s32*)(callWork + 0x34), *(s32*)(callWork + 0x38));

  clampWork = scratchpadWorkPointer;
  limit = *(s16*)(clampWork + 0x3E);
  if (limit == 0) {
    *(s16*)(clampWork + 0x3E) = -0x20;
  } else if (limit < (s16)sampledHeight) {
    *(s16*)(clampWork + 0x3E) = sampledHeight;
  }

  scratchpadWorkPointer[8] = 4;
  *(s32*)(scratchpadWorkPointer + 0x14) = 0;
  selectActiveWorkSequence(0);
  scratchpadWorkPointer[1]++;
}
