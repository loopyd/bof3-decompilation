#include "bof3/bof3.h"

void renderFullscreenColorTile(void);
void stateActiveRecordsMatch(
    void);

/* @source 0x801F6FD0
 * @behavior Thin overlay wrapper: calls the helpers at 0x801F6FF8 and 0x801F70DC in sequence.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTileSweepRecords(void) {
  renderFullscreenColorTile();
  stateActiveRecordsMatch();
}
