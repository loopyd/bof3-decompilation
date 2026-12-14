#include "bof3/bof3.h"

void renderScreenTintTile(void);

/* @source 0x801F7900
 * @behavior Draws a semitransparent 320 by 240 tile with the color bytes
 * at work offsets 0x5D through 0x5F.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderScreenTint(void) {
  renderScreenTintTile();
}
