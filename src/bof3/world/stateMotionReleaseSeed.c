#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell. The original materialises it with one
 * lui plus offset load at the opening flag clear, re-reads it through its own
 * address load for the distance call and once more after that call for the
 * seed stores, which is the same three-load shape the paired handler
 * stateMotionReleaseConsume at 0x801F3F18 keeps. */
extern u8* D_1F800044;

/* Pointer cell of the shared work record whose byte 0 takes the flag bit this
 * handler sets, whose byte 1 takes the slot-scaled code and whose halfword at
 * 0x0A this handler consumes two units of. Declared as the paired handler
 * declares it so the halfword field keeps its word stride; the two byte fields
 * are reached through a byte pointer. */
extern u16* workCounterRecordState; /* @source 0x80148210 */

/* Pointer cell of the shared 0x140-byte work-record table at 0x80145E90; the
 * distance the two are divided by is the record index of that table. */
extern u8* publishedWorkRecordState; /* @source 0x80146250 */
extern u8 partyWorkRecordTable[]; /* @source 0x80145E90 */

/* Shared resident distance routine: takes the coordinate pair and returns its
 * distance, which the callers narrow to a signed halfword. */
s32 func_80154F28(s32 x, s32 y);

/* Shared resident resource request at 0x8014D6B8: takes the resource id and
 * consumes no result. */
void selectActiveWorkSequence(u32 resource); /* @source 0x8014D6B8 */

/* @source 0x801F3E10
 * @behavior Handler 0 of the two-entry overlay handler table at 0x801F5C94,
 *           which callHandlerStepTable at 0x801F3DCC dispatches through the
 *           scratch work record's handler byte at +4 and which holds this
 *           address at the word 0x801F5C94. It clears bit 0x40 of that record's
 *           byte 0, asks the shared distance routine func_80154F28 for the
 *           distance of the record's 0x34/0x38 coordinate pair, and seeds the
 *           record: the 0x3E halfword takes that distance biased by 0x7D0, the
 *           0x20 step word takes -8, the 0x0C, 0x10 and 0x14 words are zeroed
 *           and the handler byte at +4 takes 1, which hands the next frame to
 *           the table's second entry stateMotionReleaseConsume. It then
 *           requests resource 0x3B through selectActiveWorkSequence, sets bit 0x40 of
 *           byte 0 of the shared record at 0x80148210, stores 0x14 times the
 *           index of the record published through 0x80146250 in the 0x140-byte
 *           table at 0x80145E90 into that record's byte 1, and consumes two
 *           units of its halfword at 0x0A. The index scale is the compiler's
 *           inverse of 5 followed by a six-bit shift, which divides the byte
 *           distance by 0x140. Takes no arguments and returns nothing; the
 *           0x18-byte frame only keeps $ra across the two calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateMotionReleaseSeed(void) {
  s32 index;

  D_1F800044[0] &= 0xBF;
  index = func_80154F28(*(s32*)(D_1F800044 + 0x34), *(s32*)(D_1F800044 + 0x38));
  *(s16*)(D_1F800044 + 0x3E) = index + 0x7D0;
  *(s32*)(D_1F800044 + 0x20) = -8;
  *(s32*)(D_1F800044 + 0x0C) = 0;
  *(s32*)(D_1F800044 + 0x10) = 0;
  *(s32*)(D_1F800044 + 0x14) = 0;
  D_1F800044[4] = 1;
  selectActiveWorkSequence(0x3B);
  ((u8*)workCounterRecordState)[0] |= 0x40;
  index =
      (s32)((((u32)((u8*)publishedWorkRecordState - (u8*)partyWorkRecordTable)) * 0xCCCCCCCDu)) >> 6;
  ((u8*)workCounterRecordState)[1] = (u8)(index * 0x14);
  workCounterRecordState[5] -= 2;
}
