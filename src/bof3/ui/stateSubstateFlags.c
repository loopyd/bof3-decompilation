#include "bof3/ui/game00_internal.h"

/* @behavior clears mainHandlerIndexState and bit 5 of substateFlagState unless scenario ID is 2.
 * @source 0x801C5C7C
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSubstateFlags(void) {
  u8* flags;

  if (D_80143BB0 != 2) {
    flags = &substateFlagState;
    mainHandlerIndexState = 0;
    *flags &= 0xDF;
  }
}
