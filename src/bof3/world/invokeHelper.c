#include "bof3/bof3.h"

void selectWeightedWorkRecord(void);

/* @source 0x801F2D2C
 * @behavior Thin overlay wrapper: calls the helper at 0x801F2C04 and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void invokeHelper(void) {
  selectWeightedWorkRecord();
}
