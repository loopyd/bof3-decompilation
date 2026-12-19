#include "bof3/bof3.h"

/* Party and enemy battler status halfword runs in main executable RAM, outside
 * this overlay image: the 0x140-byte party records reached through the first
 * halfword run at 0x80145F10 and the 0x118-byte enemy records reached through
 * the first halfword run at 0x801EB6B2, the same two runs the sibling battle
 * lifts stateStatusFlagResult and checkBattlerInactiveFlag4000 index. */
extern u8 partyStatusFlagsTable[]; /* @source 0x80145F10 @kind data */
extern u8 enemyStatusFlagTable[]; /* @source 0x801EB6B2 @kind data */

/* Shared main-executable availability test at 0x801DB524, passed an unsigned
 * byte and consumed as an unsigned byte: nonzero means the selector is skipped.
 * The battle/03 target owns it as checkBattlerInactiveFlag4000 and this target
 * binds the same map row. */
extern u8 checkBattlerInactiveFlag4000(u8 arg0); /* @source 0x801DB524 */

/* @source 0x800C1B08
 * @behavior Overlay index dispatcher, the third member of the handler trio the
 *           installer publishBattleHooks16 publishes into the shared battle
 *           hook slot 0x801463AC; the installer's store is the only word naming
 *           this span and no jal of the payload reaches it. It masks its
 *           argument with 0xFF and switches through the six-entry jump table at
 *           0x800C1804; modes 0, 1, 2, 4 and 5 fall straight to the one return
 *           and every path returns zero. Mode 3 walks the three party selectors
 *           0 through 2 and then the eight enemy selectors 3 through 10: for
 *           each selector whose availability test at 0x801DB524 answers zero it
 *           sets bit 0x10 of that battler's status halfword, at 0x80145F10 plus
 *           0x140 times the selector for the party arm and at 0x801EB6B2 plus
 *           0x118 times the selector minus three for the enemy arm. The switch
 *           emits the six-entry `.rodata` jump table the original links at
 *           0x800C1804 inside the payload's leading table data, which the splat
 *           map reads as the selectorCaseTargets textbin row, so target.toml
 *           carries that address as a reviewed section placement for this
 *           function.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 raiseActiveBattlerFlag(u8 mode) {
  u8 index;
  s32 offset;

  switch (mode) {
  case 0:
    break;
  case 1:
    break;
  case 2:
    break;
  case 3:
    index = 0;
    do {
      if (checkBattlerInactiveFlag4000(index) == 0) {
        u32 off;

        off = index * 0x140;
        *(u16 *)&partyStatusFlagsTable[off] |= 0x10;
      }
      index++;
    } while (index < 3);
    index = 3;
    do {
      if (checkBattlerInactiveFlag4000(index) == 0) {
        offset = (index - 3) * 0x118;
        *(u16 *)&enemyStatusFlagTable[offset] |= 0x10;
      }
      index++;
    } while (index < 11);
    break;
  case 4:
    break;
  case 5:
    break;
  }
  return 0;
}
