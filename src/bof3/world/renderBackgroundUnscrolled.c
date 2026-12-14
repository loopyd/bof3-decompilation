#include "bof3/bof3.h"

void renderScrolledBackgroundTiled(s32 arg0);
/* @source 0x801F2CC0
 * @behavior Thin overlay wrapper: calls the helper at 0x801F2E80 with argument zero.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderBackgroundUnscrolled(void) {
  renderScrolledBackgroundTiled(0);
}
