#include "bof3/world/area02613_internal.h"

/* @behavior sets bit 0x28 in the active scenario flags.
 * @source 0x801F30FC
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFlagBit28(void) {
  setSharedFlagBit((void*)D_8014686C, 0x28u);
}
