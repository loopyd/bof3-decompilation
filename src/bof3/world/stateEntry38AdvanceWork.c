#include "bof3/bof3.h"

/* @source 0x8015C088 @kind function */
extern void startFrontendSession(void);
/* @source 0x801448EB @kind data */
extern u8 uiMode;
/* @source 0x801448EC @kind data */
extern u8 fairyProgress;

/* @source 0x801F3184
 * @behavior Calls the shared front-end startup helper at 0x8015C088, writes
 *           0x38 to the shared state-entry byte at 0x801448EB, clears the
 *           progress byte at 0x801448EC, and increments the unsigned halfword
 *           at +0x7E of the supplied work record. Returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateEntry38AdvanceWork(
    u8* work) {
  startFrontendSession();
  uiMode = 0x38;
  fairyProgress = 0;
  *(u16*)(work + 0x7E) += 1;
}
