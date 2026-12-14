#include "bof3/bof3.h"

extern u8 battleTargetCode; /* @source 0x80146384 @kind data */

/* @source 0x800C1A30
 * @behavior Overlay setter: writes the constant 0x03 to the byte at 0x80146384.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateBattleTargetSelect(void) {
  battleTargetCode = 0x03;
}
