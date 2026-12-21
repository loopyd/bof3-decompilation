#include "bof3/bof3.h"

#include <stdlib.h>

extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind data */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind data */
extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */
void renderDistanceSizedQuad(void);

/* @source 0x801F2F5C
 * @behavior Byte-2 state handler entry 3 of the six-entry handler table based
 *           at 0x801F4624: when the shared camera coordinate word sharedPositionXState
 *           lies more than 0x18000 from 0x28000, or sharedPositionYState lies more than
 *           0x18000 from both 0x150000 and 0x160000, it stores 4 into the work
 *           record state byte at offset 0x02 of the record published at the
 *           scratchpad pointer cell 0x1F800044; when the shared overlay state
 *           byte at 0x8014933B reads nonzero it stores 3 into that same state
 *           byte. Every path finishes by calling the overlay record draw
 *           routine renderDistanceSizedQuad at 0x801F314C. The record pointer
 *           cell is read again for each store, and the camera words are read
 *           once each per comparison pass. Takes no arguments and returns
 *           nothing; the 0x18-byte frame keeps $ra at 0x10 across the call.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCameraOutsideFixed(void) {
  u8* work;

  if (abs(sharedPositionXState - 0x28000) > 0x18000 ||
      (abs(sharedPositionYState - 0x150000) > 0x18000 &&
       abs(sharedPositionYState - 0x160000) > 0x18000)) {
    work = D_1F800044;
    work[2] = 4;
  }
  if (overlayDrawMode != 0) {
    work = D_1F800044;
    work[2] = 3;
  }
  renderDistanceSizedQuad();
}
