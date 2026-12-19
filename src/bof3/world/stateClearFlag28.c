#include "bof3/world/area02613_internal.h"

/* @behavior clears bit 0x28 in the active scenario flags.
 * @source 0x801F3124
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClearFlag28(void) {
  clearSharedFlagBit((void*)D_8014686C, 0x28u);
}
