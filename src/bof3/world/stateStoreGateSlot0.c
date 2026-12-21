#include "bof3/bof3.h"

extern u8 D_801490C7;
extern u16 D_801490A8;
extern u8 selectionGatePairState[2]; /* @source 0x801F2944 */

/* @source 0x801F3D94
 * @behavior Publishes the shared gate byte D_801490C7 into slot 0 of the
 * two-byte pair selectionGatePairState and stores 0xFFFF into the shared status halfword
 * D_801490A8.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStoreGateSlot0(void) {
  u8 gate;

  gate = D_801490C7;
  D_801490A8 = 0xFFFF;
  selectionGatePairState[0] = gate;
}
