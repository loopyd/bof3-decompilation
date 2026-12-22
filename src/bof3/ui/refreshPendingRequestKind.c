#include "bof3/ui/game00_internal.h"

/* @behavior searches the eleven u16 context-seed entries of acceptedContextSeedTable for the
 * current context seed selectionContextSeedState, stores request kind 11 (0xB) into the pending
 * request kind byte frontRequestKindState on a hit, and otherwise stores 1 after the table
 * has been exhausted.
 * @source 0x801A02E8
 * @status exact
 * @match 100.00
 * @residual none
 * Live audit is instruction- and byte-exact: 24/24 instructions, 96 bytes.
 * The seed is read through a non-volatile view (`*(u16*)&selectionContextSeedState`) because
 * the original materialises exactly one non-volatile `lhu` in the loop
 * preheader, before the hoisted `li 11` store constant and the table base, and
 * compares that raw halfword; the reviewed `volatile` declaration would force a
 * per-iteration reload plus an `andi` halfword promotion.
 */
void refreshPendingRequestKind(void) {
  s32 i;
  u16 seed;

  i = 0;
  seed = *(u16*)&selectionContextSeedState;
  for (; i < 11; i++) {
    if (seed == acceptedContextSeedTable[i]) {
      frontRequestKindState = 11;
      return;
    }
  }
  if (i == 11) {
    frontRequestKindState = 1;
  }
}
