#include "bof3/world/area02613_internal.h"

/* @behavior clears bit 0x2B in the active scenario flags.
 * @source 0x801F3174
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClearFlag2B(void) {
  clearSharedFlagBit((void*)D_8014686C, 0x2Bu);
}
