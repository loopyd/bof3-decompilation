#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell bound by this target's own map row. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle target byte; bit 0x40 selects the enemy or party selector set. */
extern u8 D_80146384; /* @source 0x80146384 @kind data */

/* Scratchpad accumulator words: signed sum and available-record count. */
extern s32 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern s32 scratchpadAngleState; /* @source 0x1F800004 @kind data */

/* Field 0x3E of the 0x118-byte enemy records based at 0x801EB630. */
extern u8 D_801EB66E[]; /* @source 0x801EB66E @kind data */

/* Field 0x3E of the 0x140-byte party records based at 0x80145E90. */
extern u8 sharedPositionDistanceState[]; /* @source 0x80145ECE @kind data */

/* Shared main-executable availability helper, called with a byte selector and
 * consumed as an unsigned byte; nonzero skips the selector. */
extern u8 func_801DB524(u8 arg0); /* @source 0x801DB524 */

/* @source 0x801EF6A0
 * @behavior Reads the shared battle target byte at 0x80146384 and tests bit
 *           0x40. With that bit set it walks the eight enemy selectors 3
 *           through 10, otherwise the three party selectors 0 through 2. For
 *           each selector it calls the shared main-executable availability
 *           helper func_801DB524 with the selector masked to a byte and skips
 *           the selector when the helper unsigned byte answer is nonzero. For
 *           an available selector it adds the signed halfword at offset 0x3E
 *           of the corresponding 0x118-byte enemy record at 0x801EB66E or
 *           0x140-byte party record at 0x80145ECE to the scratchpad word at
 *           0x1F800000 and increments the scratchpad word at 0x1F800004. Both
 *           scratchpad words start at zero. After the walk it divides the
 *           accumulated word by the count with signed division and stores the
 *           low halfword of the quotient at offset 0x3E of the work object
 *           published through the scratchpad pointer cell 0x1F800044. Takes no
 *           arguments, returns nothing, and uses a 0x20-byte frame keeping
 *           $ra, $s2, $s1 and $s0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishAverageEligibleDistance(void) {
  u8 index;
  s32 offset;

  scratchpadAngleState = 0;
  FIELD_REF(s32, &scratchpadTypeFlagsTable, 0) = 0;
  if (D_80146384 & 0x40) {
    index = 0;
    do {
      if (func_801DB524((u8)(index + 3)) == 0) {
        offset = index * 0x118;
        FIELD_REF(s32, &scratchpadTypeFlagsTable, 0) += *(s16 *)&D_801EB66E[offset];
        FIELD_REF(s32, &scratchpadTypeFlagsTable, 4)++;
      }
      index++;
    } while (index < 8);
  } else {
    index = 0;
    do {
      if (func_801DB524(index) == 0) {
        offset = index * 0x140;
        FIELD_REF(s32, &scratchpadTypeFlagsTable, 0) += *(s16 *)&sharedPositionDistanceState[offset];
        FIELD_REF(s32, &scratchpadTypeFlagsTable, 4)++;
      }
      index++;
    } while (index < 3);
  }
  FIELD_REF(s16, g_battle_work, 0x3E) = scratchpadTypeFlagsTable / scratchpadAngleState;
}
