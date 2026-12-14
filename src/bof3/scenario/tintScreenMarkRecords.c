#include "bof3/bof3.h"

void renderScreenTintTile(void);
void markSelectedWorkRecords(void);

/* @source 0x801F8930
 * @behavior Draws the screen tint, then scans 30 work records and sets
 * byte 0x29 to 3 for records that pass the selection checks.
 * @status exact
 * @match 100.00
 * @residual none
 */
void tintScreenMarkRecords(void) {
  renderScreenTintTile();
  markSelectedWorkRecords();
}
