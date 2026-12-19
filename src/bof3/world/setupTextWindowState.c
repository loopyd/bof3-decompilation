#include "bof3/bof3.h"

void startFrontendSession(void);
extern s8 uiMode;
extern s8 fairyProgress;
extern s8 fairySlotIndexState;

/* @source 0x801F2C04
 * @behavior Initialises this overlay's shared text-window state: calls the helper
 * startFrontendSession, then writes 0x2C, 0 and 0x0B to the three consecutive shared bytes at
 * 0x801448EB, 0x801448EC and 0x801448ED.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupTextWindowState(void) {
  startFrontendSession();
  uiMode = 0x2C;
  fairyProgress = 0;
  fairySlotIndexState = 0xB;
}
