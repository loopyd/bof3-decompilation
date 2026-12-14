#include "bof3/bof3.h"

/* Shared gate byte this step tests. Siblings in this overlay read the same cell
 * to publish statuses 9 through 14, so it is the overlay's one gate counter. */
extern s8 D_801490C7; /* @source 0x801490C7 @kind data */

/* Shared status halfword this step publishes. */
extern u16 D_801490A8; /* @source 0x801490A8 @kind data */

/* The six status handlers occupy 0x801F3820 through 0x801F3834.
 * This entry at 0x801F382C alone tests for gate value 2. */

/* @source 0x801F311C
 * @behavior Loads the shared gate byte D_801490C7 and, when it equals 2,
 *           stores 0xC into the shared status halfword D_801490A8; when the
 *           gate byte differs from 2 it stores 0xFFFF into D_801490A8 instead.
 * @status exact
 * @match 100.00
 * @residual none
 */
void writeGate2Status12Match(void) {
  if (D_801490C7 == 2) {
    D_801490A8 = 0xC;
  } else {
    D_801490A8 = 0xFFFF;
  }
}
