#include "bof3/scenario/sce10eff_internal.h"

/* @behavior dispatches byte 3 of the scratchpad-resident state object through
 * the local handler table, projects the scratch position, and, while that byte
 * stays non-zero, rebuilds the scene transform, submits the local primitive
 * batch and restores the matrix stack.
 * @source 0x801D0FAC
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderModeBands(void) {
  u8* scratch;
  u8  handler_index;
  u32 slot_offset;

  slot_offset = 0x44u;
  scratch = PSX_REF(u8*, SPAD_BASE + slot_offset);
  handler_index = scratch[3];
  bandModeStepTable[handler_index]();

  projectScratchScreenPosition();

  scratch = PSX_REF(u8*, SPAD_BASE + slot_offset);
  if (scratch[3] != 0u) {
    setupSceneObjectTransform();
    renderTranslucentRadialBands(0x60, 0x20, 0x7);
    PopMatrix();
  }
}
