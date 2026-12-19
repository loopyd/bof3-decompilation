#include "bof3/world/area02613_internal.h"

/* @behavior clears bit 0x2C in the active scenario flags.
 * @source 0x801F31C4
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClearFlag2C(void) {
  clearSharedFlagBit((void*)D_8014686C, 0x2Cu);
}
