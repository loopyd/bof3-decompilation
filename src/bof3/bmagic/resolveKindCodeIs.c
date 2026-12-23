#include "bof3/bof3.h"

/* Shared battle state byte outside this overlay. The battle entry routines
 * store 4 into it when a battle starts (src/bof3/battle/func_8009F52C.c), so
 * the guard below keeps the kind mapping off every other battle phase. */
extern u8 battleActionModeState; /* @source 0x80146375 @kind unknown */

/* Shared battle kind halfword outside this overlay. The sibling battle lifts
 * read it as the selected battle kind
 * (src/bof3/bmagic/resolveKindResultCodeBmagicMagic03903_801EEF3C.c). */
extern u16 battleKindState; /* @source 0x801463C0 @kind unknown */

/* @source 0x801EF34C
 * @behavior Reads the battle state byte at 0x80146375 once. While it is not
 *           four it reads the battle kind halfword at 0x801463C0 and returns
 *           three, except for the kind 0x112, which it overwrites with 0x5A
 *           before returning zero. While the state byte is four it reads the
 *           kind halfword once and maps it through a sparse switch of eight
 *           cases: kinds 0x1E, 0x58 and 0xBE return one, kinds 0x1F, 0x59 and
 *           0xBF return two, kinds 0x5A and 0xC0 return zero, and every other
 *           kind returns three. The compiler balances that switch into a
 *           comparison tree whose pivots are 0x59, 0x1F, 0xBE, 0x5A, 0xBF and
 *           0xC0, and every leaf jumps to the one return block with its own
 *           constant parked in a branch delay slot, so the body is a leaf with
 *           no frame and 0xE4 bytes. No jal in this payload reached it and no
 *           pointer word names it, so its caller was the overlay loader or a
 *           script-invoked callback, and it takes no arguments.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 resolveKindCodeIs(void) {
  u16 kind;

  if (battleActionModeState == 4) {
    kind = battleKindState;
    switch (kind) {
      case 0x5A:
      case 0xC0:
        return 0;
      case 0x1E:
      case 0x58:
      case 0xBE:
        return 1;
      case 0x1F:
      case 0x59:
      case 0xBF:
        return 2;
    }
  } else if (battleKindState == 0x112) {
    battleKindState = 0x5A;
    return 0;
  }
  return 3;
}
