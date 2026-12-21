#include "bof3/bof3.h"

/* @source 0x801490C7 @kind data */
extern s8 D_801490C7;
/* @source 0x801490A8 @kind data */
extern u16 D_801490A8;
/* @source 0x801F294C @kind data */
extern u8 overlayStepGroupState; /* @source 0x801F294C */

/* @source 0x801F3DDC
 * @behavior Reads the shared gate byte D_801490C7. When it is zero, stores
 * 0xFFFF into the shared status halfword D_801490A8 and clears the byte at
 * 0x801F294C. Otherwise stores 0xF7 into that halfword and 4 into that byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateGateDualStore(void) {
  if (D_801490C7 == 0) {
    D_801490A8 = 0xFFFF;
    overlayStepGroupState = 0;
  } else {
    D_801490A8 = 0xF7;
    overlayStepGroupState = 4;
  }
}
