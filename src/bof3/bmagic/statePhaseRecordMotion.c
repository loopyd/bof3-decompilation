#include "bof3/bof3.h"

extern u8 *stateActiveRecordPointer; /* @source 0x801F24E0 @kind data */
extern u8 D_801F1C54[]; /* @source 0x801F1C54 @kind data */
extern u8 D_801F1C74[]; /* @source 0x801F1C74 @kind data */
extern s16 scratchpadExtentState; /* @source 0x1F800006 @kind data */
extern u32 primaryMotionBase[]; /* @source 0x80149308 @kind unknown */
extern u32 D_8014930C[]; /* @source 0x8014930C @kind unknown */
extern u32 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Shared angular sample helpers, taken as sines of the published phase. */
extern s32 mathSineFixed(s32 phase); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 phase); /* @source 0x801783C8 */

/* @source 0x801F153C
 * @behavior Reads the record pointer cell at 0x801F24E0 and uses the record
 * byte at offset 0x7 as an unsigned index into the byte table at 0x801F1C54;
 * the selected byte shifted left six becomes the phase published to the shared
 * scratchpad halfword at 0x1F800006, and the same shift is passed to the shared
 * angular helper at 0x801782FC. That helper's result is scaled by eight and
 * added to the word at 0x80149308 to form the record word at offset 0x14. The
 * phase is then read back from 0x1F800006 as a signed halfword, passed to the
 * second shared angular helper at 0x801783C8, and that result scaled by eight
 * and added to the word at 0x8014930C forms the record word at offset 0x18.
 * Word 0x3C of the record reached through the pointer cell at 0x801EB4E0 is
 * copied into the record word at offset 0x1C, and the same record byte 0x7
 * indexes the byte table at 0x801F1C74, whose selected byte shifted left six is
 * added to the record halfword at 0x1E. The record halfword at offset 0xC is
 * then set to 0x40 and the byte at offset 0x5 to 0x10. Two closing statements
 * re-read the cell at 0x801F24E0 to store 8 into the record byte at offset 0x6
 * and to increment the record byte at offset 0x2. Takes no arguments and
 * returns nothing; the roles of record bytes 0x5, 0x6 and 0x7 and of the record
 * halfwords at 0xC and 0x1E remain offset-based. Its address is the first word
 * of the three-entry handler table at 0x801F1C94.
 * @status exact
 * @match 100.00
 * @residual none
 */
void statePhaseRecordMotion(
    void) {
  u8 speed;
  s32 sine;
  s32 cosine;
  s16 *phase;
  u32 *words;
  u8 step;

  speed = D_801F1C54[stateActiveRecordPointer[7]];
  phase = &scratchpadExtentState;
  *phase = speed << 6;
  sine = mathSineFixed(speed << 6);
  *(s32 *)(stateActiveRecordPointer + 0x14) = primaryMotionBase[0] + ((sine << 6) >> 3);
  cosine = mathCosineFixed(*phase);
  words = (u32 *)stateActiveRecordPointer;
  words[6] = D_8014930C[0] + ((cosine << 6) >> 3);
  words[7] = battleCurrentLocalWork[15];
  step = D_801F1C74[((u8 *)words)[7]];
  ((u16 *)words)[6] = 0x40;
  ((u8 *)words)[5] = 0x10;
  ((u16 *)words)[0xF] += step << 6;
  ((u8 *)stateActiveRecordPointer)[6] = 8;
  ((u8 *)stateActiveRecordPointer)[2]++;
}
