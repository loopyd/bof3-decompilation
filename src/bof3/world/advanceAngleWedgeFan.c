#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

void renderScratchWedgeFan(u8* position, s16 extent, s32 flags);

/* @source 0x801F3064
 * @behavior Entry 1 of the work state byte 1 handler run at 0x801F5090. It
 *           advances the angle halfword at offset 0x2E of the work record
 *           published at the scratchpad pointer cell 0x1F800044 by 0x18 and
 *           passes it with the work position triple at 0x34 and colour flag
 *           mask 7 to the overlay wedge fan renderer 0x801F36C0. It then
 *           reloads the pointer cell and decrements the record countdown byte
 *           0x09; on the frame that byte reaches zero it stores 0x40 into the
 *           countdown byte and advances the reloaded state byte 0x01 by one.
 *           Takes no arguments and returns nothing; its 0x18-byte frame only
 *           keeps $ra at 0x10 across the draw call.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceAngleWedgeFan(void) {
  u8* work;

  work = scratchpadWorkPointer;
  *(u16*)(work + 0x2e) += 0x18;
  renderScratchWedgeFan(work + 0x34, (s16)*(u16*)(work + 0x2e), 7);
  if (--scratchpadWorkPointer[9] == 0) {
    scratchpadWorkPointer[9] = 0x40;
    scratchpadWorkPointer[1]++;
  }
}
