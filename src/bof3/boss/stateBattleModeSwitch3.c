#include "bof3/bof3.h"

/* Shared battle mode byte this handler stores 7 into; the sibling lift of the
 * same family names the byte at 0x80146255 battleModeState. */
extern u8 D_80146255; /* @source 0x80146255 @kind unknown */

/* Shared battle flag bytes: 0x80146328 is the battle flag byte whose 0x1 bit
 * selects the arm, and 0x80146325 the byte whose 0x80 bit the taken arm
 * raises. */
extern u8 battleStateFlags; /* @source 0x80146328 @kind unknown */
extern u8 D_80146325; /* @source 0x80146325 @kind unknown */

/* Shared action byte this handler either stores 0x32 into or advances; the
 * shared map already names the word. */
extern u8 D_80146875; /* @source 0x80146875 @kind unknown */

/* Shared mode-tuple service the whole archive family runs at the end of its
 * battle-flag state switch: 0x801DDF28 seeds the three-byte battle mode tuple
 * with 5, 3 and 0. */
void func_801DDF28(void); /* @source 0x801DDF28 */

/* @source 0x800C2524
 * @behavior Overlay battle-flag state switch, the first member of the handler
 * trio the exact installer publishBattleHooks12 publishes into the shared
 * battle hook slot 0x801463A4; no jal in this payload reaches it and the
 * installer's store is the only word naming it. It loads the shared battle
 * flag byte battleStateFlags and tests bit 0x1. While the bit is set it stores 7
 * into the shared battle mode byte D_80146255, raises bit 0x80 of the shared
 * battle byte D_80146325, runs func_801DDF28 and then stores 0x32 into the
 * shared action byte D_80146875. While the bit is clear it first advances
 * D_80146875 by one and then runs the same service. It reads no other state,
 * takes no arguments, returns nothing, and its 0x18-byte frame keeps $ra at
 * 0x10 across the call. Same body as the sibling mode switches 0x800C1DE4 and
 * 0x800C2188 of this target: it agrees with 0x800C1DE4 in every word but the
 * address of its own epilogue, and with 0x800C2188 in every word but that mode
 * literal (7 here, 8 there).
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateBattleModeSwitch3(void) {
  if (battleStateFlags & 0x1) {
    D_80146255 = 7;
    D_80146325 |= 0x80;
    func_801DDF28();
    D_80146875 = 0x32;
  } else {
    u8* action;

    action = &D_80146875;
    *action = (u8)(*action + 1);
    func_801DDF28();
  }
}
