#include "bof3/bof3.h"

void renderFullscreenTintTile(void);
void stateActiveRecordsBase(void);

/* @source 0x801F2EB0
 * @behavior Thin overlay wrapper: calls the helpers at 0x801F2ED8 and 0x801F2FCC
 *           in sequence and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void callActiveRecordsBase(void) {
  renderFullscreenTintTile();
  stateActiveRecordsBase();
}
