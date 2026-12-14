#include "bof3/bof3.h"

extern u8 *scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
void setupVerticesCentreAngles(
    u8 *work);
void renderTranslucentGouraudQuad(
    u8 *work);

/* @source 0x801F7C50
 * @behavior Calls local helpers 0x801F7FFC and 0x801F8170 with the same
 * work pointer plus 0x0C, then decrements unsigned work byte 9. When the
 * decremented byte is zero, reloads it with 128 and increments work byte 1.
 * Reloads the scratchpad work pointer after each store that can alias its
 * cell. Takes no arguments and returns no value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void tickCountdownReload128Step(void) {
  u8 *work;

  work = scratchpadWorkPointer + 0x0C;
  setupVerticesCentreAngles(
      work);
  renderTranslucentGouraudQuad(
      work);
  if (--scratchpadWorkPointer[9] == 0) {
    scratchpadWorkPointer[9] = 128;
    scratchpadWorkPointer[1]++;
  }
}
