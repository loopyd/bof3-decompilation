#include "bof3/bof3.h"

void renderScreenTintTile(void);
void applyInvertedPartyTint(void);

/* @source 0x801F85F0
 * @behavior Draws the screen tint, then writes the negated half of the
 * signed tint byte at offset 0x5D to all three color channels of each
 * party record except ID 7.
 * @status exact
 * @match 100.00
 * @residual none
 */
void tintScreenAndParty(void) {
  renderScreenTintTile();
  applyInvertedPartyTint();
}
