#include "bof3/bof3.h"

/* Global gate halfword: the handler acts only while it is clear. */
extern u16 frontModeGateState; /* @source 0x80143C40 @kind data */

/* Front-end selection index byte. */
extern u8 frontSelectionState; /* @source 0x80145029 @kind data */

/* Shared effect-bank byte. */
extern u8 D_8014832E; /* @source 0x8014832E @kind unknown */

/* Four-byte-stride EXE record bytes selected by the front-end index. */
extern u8 D_80181EBA[]; /* @source 0x80181EBA @kind data */
extern u8 D_80181EBB[]; /* @source 0x80181EBB @kind data */

/* Overlay selection byte published by this step. */
extern u8 D_801DB0CC; /* @source 0x801DB0CC @kind data */

/* Step group of this overlay. */
extern u8 overlayStepGroupState; /* @source 0x801F294C @kind data */
extern u8 D_801F294D; /* @source 0x801F294D @kind data */

/* Shared selection effect of the resident executable. */
extern void func_8015D404(u32 arg0, s32 arg1); /* @source 0x8015D404 */

/* Front-end slot starter of the resident executable. */
extern void func_80161BBC(u32 slot_id); /* @source 0x80161BBC */

extern void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 @kind function */

/* @source 0x801D50E4
 * @behavior Step handler of this overlay: it returns while the global gate
 *           halfword 0x80143C40 is nonzero. Otherwise it publishes the
 *           front-end selection index 0x80145029 into the overlay selection
 *           byte 0x801DB0CC, clears the shared effect-bank byte 0x8014832E,
 *           scales the index by four and runs the shared selection effect
 *           func_8015D404 on the two leading bytes of the record pair
 *           0x80181EBA and 0x80181EBB. It then starts front-end slot 0x67
 *           through func_80161BBC, waits by calling func_8014B87C(1) while
 *           func_80162D00 reports zero, queues the front-end cue (0x67, 100,
 *           8) through activateFrontendSelection, clears the byte-1 step index at
 *           0x801F294D and advances the byte-0 step index at 0x801F294C by
 *           one. It takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void applySelectionLoadStep(void) {
  u8 value;
  u32 scaled;
  u8 step;

  if (frontModeGateState != 0) {
    return;
  }
  value = frontSelectionState;
  D_8014832E = 0;
  D_801DB0CC = value;
  scaled = value << 2;
  func_8015D404(D_80181EBA[scaled], D_80181EBB[scaled]);
  func_80161BBC(0x67);
  while (func_80162D00() == 0) {
    func_8014B87C(1);
  }
  activateFrontendSelection(0x67, 0x64, 8);
  step = overlayStepGroupState;
  D_801F294D = 0;
  overlayStepGroupState = step + 1;
}
