#include "bof3/ui/shop00_internal.h"

/* @source 0x801DE3C8
 * @behavior when the global gate halfword frontModeGate is clear, calls the
 *           main-exe frontend mode setter setFrontLocalMode with the constant 3
 *           and then increments the UI sub-step byte D_80148652; when the gate
 *           is set neither the call nor the byte store happens.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setFrontendModeStep(void) {
  if (frontModeGate == 0) {
    setFrontLocalMode(3);
    /* The original materializes the sub-step byte's address once in $v1 and
     * reuses it for the load and the store (lui+addiu / lbu / sb through v1);
     * a plain symbol access folds a fresh %lo offset per access instead
     * (sibling shape: rebuildFieldRecordsStep, same counter family). */
    PSX_REF(u8, (u32)&D_80148652) += 1;
  }
}
