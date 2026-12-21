#include "bof3/bof3.h"

extern s8 D_801490C7;
extern u16 D_801490A8;
extern u8 uiMode; /* @source 0x801448EB */
extern u8 fairyProgress; /* @source 0x801448EC */
extern u8 fairySlotIndexState; /* @source 0x801448ED */

/* @source 0x801F40CC
 * @behavior Overlay state setter: stores 0xFFFF into the shared status halfword
 *           at 0x801490A8 on every path (`ori v0,0,0xFFFF`, `sh`), and when the
 *           shared gate byte at 0x801490C7 is zero (`lb`, so the cell is s8) it
 *           writes the shared state-entry tuple 0x801448EB = 0x0A, 0x801448EC =
 *           5 and 0x801448ED = 0xFF (`addiu v0,0,0xA` fills the `bnez` delay
 *           slot, then the remaining `addiu`s carry 0x5 and 0xFF into their own
 *           `sb`). No arguments, no return value.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setProgress5GateClear(void) {
  D_801490A8 = 0xFFFFu;
  if (D_801490C7 == 0) {
    uiMode = 0xA;
    fairyProgress = 5;
    fairySlotIndexState = 0xFF;
  }
}
