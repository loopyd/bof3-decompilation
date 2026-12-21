#include "bof3/bof3.h"

extern s8 uiMode; /* @source 0x801448EB */
extern s8 fairyProgress; /* @source 0x801448EC */
extern s8 fairySlotIndexState; /* @source 0x801448ED */

void startFrontendSession(void); /* @source 0x8015C088 */

/* @source 0x801F45E4
 * @behavior Runs the shared front-end startup helper at 0x8015C088 and then
 *           writes 0x2C, 0 and 1 to the three consecutive shared mode bytes at
 *           0x801448EB, 0x801448EC and 0x801448ED; takes no arguments and
 *           returns nothing. The byte at 0x801448EB is the front-end state
 *           selector indexed into the callback table by dispatchIndexedState
 *           handler, so this is the overlay's state-entry tuple write, and the
 *           0x18-byte frame keeps only $ra at +0x10. No word or call inside this
 *           payload names the span, so the overlay loader is its only caller and
 *           its argument roles stay structural.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupFrontendMode44Slot1(void) {
  startFrontendSession();
  uiMode = 0x2C;
  fairyProgress = 0;
  fairySlotIndexState = 1;
}
