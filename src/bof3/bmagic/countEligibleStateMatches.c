#include "bof3/bof3.h"

/* Enemy record table in main executable RAM at 0x801EB630 with a 0x118-byte
 * record stride. This body reads byte 0x01 of the record selected by the loop
 * ordinal plus three, so 0x801EB631[(index + 3) * 0x118]. The address sits
 * outside this overlay's image and the target's generated undefined_syms_auto
 * table binds it, so no target-map row is added here. */
extern u8 D_801EB631[]; /* @source 0x801EB631 @kind table */

/* Party record table in main executable RAM at 0x80145E90 with a 0x140-byte
 * record stride. This body reads byte 0x01 of the record selected by the loop
 * ordinal, 0x80145E91[index * 0x140]. The address sits outside this overlay's
 * image and the target's generated undefined_syms_auto table binds it, so no
 * target-map row is added here. */
extern u8 workRecordGateTable[]; /* @source 0x80145E91 @kind table */

/* Shared battler-status helper in the main executable at 0x801DB524, outside
 * this overlay's image. It reports whether one battler slot is unavailable, so
 * a zero byte answer selects an eligible slot; the body tests the truncated
 * byte answer for zero. Bound by this target's map row. */
extern u8 checkBattlerInactiveFlag4000(u8 arg0); /* @source 0x801DB524 */

/* @source 0x801F04A4
 * @behavior Counts the eligible battler records in state 6 across the enemy
 *           and party rosters. The 0x28-byte frame keeps $ra at 0x20, $s3 at
 *           0x1C, $s2 at 0x18, $s1 at 0x14 and $s0 at 0x10 across the calls.
 *           First it walks the eight enemy-panel ordinals 0 through 7: for each
 *           ordinal it calls checkBattlerInactiveFlag4000 with the ordinal plus
 *           three truncated to a byte, and only when that helper's truncated
 *           byte answer is zero it reads 0x801EB631[(ordinal + 3) * 0x118] and
 *           increments the count when the byte reads 6. Then it walks the three
 *           party ordinals 0 through 2: for each ordinal it calls
 *           checkBattlerInactiveFlag4000 with the truncated ordinal and only
 *           when that answer is zero it reads 0x80145E91[ordinal * 0x140] and
 *           increments the count when the byte reads 6. It then returns the
 *           count truncated to an unsigned byte and writes no state; its only
 *           incoming call is the jal at 0x801EEF70 in finishWhenGateClear, which
 *           invokes it with no arguments and tests the truncated byte answer
 *           for zero before raising bit 0x4 of the shared halfword at
 *           0x801462E8 and calling clearQueuedSlotState.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 countEligibleStateMatches(void) {
  u8 index;
  u32 enemyOffset;
  u32 partyOffset;
  s32 count;

  count = 0;
  for (index = 0; index < 8; index++) {
    if ((u8)checkBattlerInactiveFlag4000((u8)(index + 3)) == 0) {
      enemyOffset = (index + 3) * 0x118;
      if (D_801EB631[enemyOffset] == 6) {
        count++;
      }
    }
  }
  for (index = 0; index < 3; index++) {
    if ((u8)checkBattlerInactiveFlag4000(index) == 0) {
      partyOffset = index * 0x140;
      if (workRecordGateTable[partyOffset] == 6) {
        count++;
      }
    }
  }
  return count;
}
