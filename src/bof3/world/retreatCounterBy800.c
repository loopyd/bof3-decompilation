#include "bof3/bof3.h"

extern s32 scenarioBandBoundTable; /* @source 0x801468BC */

/* @source 0x801F4424
 * @behavior Decrements the shared 32-bit work counter at 0x801468BC by 0x800
 *           in place and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void retreatCounterBy800(void) {
  s32* counter;
  s32 value;

  counter = &scenarioBandBoundTable;
  value = *counter;
  value -= 0x800;
  *counter = value;
}
