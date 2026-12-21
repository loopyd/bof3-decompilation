#include "bof3/bof3.h"

/* Shared overlay state byte at 0x8014933B, bound by this target's map. The
 * overlay setter 0x801F4118 writes 1 here and the state dispatch table at
 * 0x801F4138 selects its handlers from the work dispatch byte instead, while
 * this state-2 branch checks the shared byte directly. */
extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */

/* Scratchpad work-record pointer cell at 0x1F800044. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Overlay rotated panel grid draw routine at 0x801F3030, lifted in this
 * target. It takes one signed mode argument that it stores on its frame and
 * uses as the tint of its layered textured panels. */
void renderRotatedPanelGrid(s32 mode);

/* Overlay draw-area move packet emitter at 0x801F3850, lifted in this target.
 * It emits the single move packet for the shared 0x10 by 0x20 cell. */
void emitMoveOffsetHalf(void);

/* @source 0x801F2CF0
 * @behavior Entry 2 of the state dispatch table at 0x801F4138 of the shared
 *           work-byte-2 dispatcher 0x801F2C04. When the shared overlay state
 *           byte at 0x8014933B reads 2 it loads the scratch work record
 *           through the scratchpad pointer cell 0x1F800044 and advances its
 *           dispatch state byte +0x02 by one. It then always loads the record
 *           again, increments its counter byte +0x09 while that byte is below
 *           0x20, and calls the overlay rotated panel grid draw routine at
 *           0x801F3030 with 0x20 minus the counter byte. It then increments
 *           the record byte +0x0A by one, masks that byte to 0x3F, and calls
 *           the draw-area move packet emitter 0x801F3850. Every statement
 *           re-reads the pointer cell because each store through the record
 *           may republish it. Takes no arguments and returns nothing; its
 *           0x18-byte frame keeps only $ra at +0x10 across the calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvanceCounterEmit(void) {
  if (overlayDrawMode == 2) {
    D_1F800044[2]++;
  }
  if (D_1F800044[9] < 0x20) {
    D_1F800044[9]++;
  }
  renderRotatedPanelGrid(0x20 - D_1F800044[9]);
  D_1F800044[0xA]++;
  D_1F800044[0xA] &= 0x3F;
  emitMoveOffsetHalf();
}
