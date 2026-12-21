#include "bof3/bof3.h"

extern s8 areaMode; /* @source 0x801490C7 @kind unknown */
extern u16 areaStatusCode; /* @source 0x801490A8 @kind unknown */
extern u8 uiMode; /* @source 0x801448EB */
extern u8 fairyProgress; /* @source 0x801448EC */
extern u8 fairySlotIndexState; /* @source 0x801448ED */

/* @source 0x801F3BCC
 * @behavior Overlay state setter: stores 0xFFFF into the shared status halfword
 *           at 0x801490A8 on every path (`ori v0,0,0xFFFF`, `sh`), and when the
 *           shared gate byte at 0x801490C7 is zero (`lb`, so the cell is s8) it
 *           writes the shared state-entry tuple 0x801448EB = 0x0A, 0x801448EC =
 *           5 and 0x801448ED = 0xFF (`addiu v0,0,0xA` fills the `bnez` delay
 *           slot, then each `sb` carries its own constant in `v0`). No
 *           arguments, no return value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setProgress5GateClear(void) {
  areaStatusCode = 0xFFFFu;
  if (areaMode == 0) {
    uiMode = 0xA;
    fairyProgress = 5;
    fairySlotIndexState = 0xFF;
  }
}
