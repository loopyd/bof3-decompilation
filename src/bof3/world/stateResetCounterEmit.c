#include "bof3/bof3.h"

/* Shared overlay state byte at 0x8014933B, bound by this target's map. The
 * overlay setter 0x801F4118 writes 1 here while this state-3 branch tests it
 * directly. */
extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */

/* Scratchpad work-record pointer cell at 0x1F800044. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Overlay rotated panel grid draw routine at 0x801F3030, lifted in this
 * target. It takes one signed mode argument used as the panel tint. */
void renderRotatedPanelGrid(s32 mode);

/* Overlay draw-area move packet emitter at 0x801F3850, lifted in this target. */
void emitMoveOffsetHalf(void);

/* @source 0x801F2DB0
 * @behavior Entry 3 of the state dispatch table at 0x801F4138 of the shared
 *           work-byte-2 dispatcher 0x801F2C04. When the shared overlay state
 *           byte at 0x8014933B reads 3 it loads the scratch work record
 *           through the scratchpad pointer cell 0x1F800044, clears its counter
 *           byte +0x09 to zero, and then loads the record again to advance its
 *           dispatch state byte +0x02 by one. It then always calls the overlay
 *           rotated panel grid draw routine at 0x801F3030 with mode 0. It
 *           finally loads the record again and adds 2 to its byte +0x0A,
 *           masks that byte to 0x3F, and calls the draw-area move packet
 *           emitter 0x801F3850. Every statement re-reads the pointer cell.
 *           Takes no arguments and returns nothing; its 0x18-byte frame keeps
 *           only $ra at +0x10 across the calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateResetCounterEmit(void) {
  if (overlayDrawMode == 3) {
    D_1F800044[9] = 0;
    D_1F800044[2]++;
  }
  renderRotatedPanelGrid(0);
  D_1F800044[0xA] += 2;
  D_1F800044[0xA] &= 0x3F;
  emitMoveOffsetHalf();
}
