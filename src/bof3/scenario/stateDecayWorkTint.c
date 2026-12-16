#include "bof3/scenario/scena00_internal.h"

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F73A8
 * @behavior Takes no arguments and returns nothing: reseeds the scratchpad work
 * object's sprite through renderObjectTintSprite(1), then darkens that
 * object's three color channels (bytes 0x5D/0x5E/0x5F, the r0/g0/b0 the seeder
 * copies into the SPRT) by 2 each; once the channel at 0x5D reads exactly zero
 * it clears the object's byte at 0x09 and resets the shared work flags through
 * stateClearWorkHead.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateDecayWorkTint(void) {
  renderObjectTintSprite(1);
  scratchpadWorkPointer[0x5D] -= 2;
  scratchpadWorkPointer[0x5E] -= 2;
  scratchpadWorkPointer[0x5F] -= 2;

  if (scratchpadWorkPointer[0x5D] == 0) {
    scratchpadWorkPointer[9] = 0;
    stateClearWorkHead();
  }
}
