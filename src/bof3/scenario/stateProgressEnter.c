#include "bof3/bof3.h"

/* @source 0x80144EC8 @kind data */
extern u8 progressEntryState[];
extern u32 g_ScenarioProgress;
extern s8 D_80146872;

void reinitializeAllKeepFlagged(void);
void replaceMatchingCodes(void);
void setSharedFlagBit(void* bitmap, u8 bit_index);

/* @source 0x801FA2D0
 * @behavior Clears the byte at 0x80144EC8 and the scenario-progress word at
 * 0x80146864, then sets the progress-handler phase byte at 0x80146872 to 1.
 * Calls the overlay helpers at 0x801FA32C and 0x801FE12C in order, then sets
 * bit 0x43 in the bitmap beginning at state-byte offset 0x60 (0x80144F28).
 * The resident helper at 0x8015B580 selects byte (bit_index >> 3) and ORs
 * that byte with 1 << (bit_index & 7). No incoming arguments are consumed.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateProgressEnter(void) {
  u8* state = progressEntryState;

  state[0] = 0;
  g_ScenarioProgress = 0;
  D_80146872 = 1;
  reinitializeAllKeepFlagged();
  replaceMatchingCodes();
  setSharedFlagBit(state + 0x60, 0x43);
}
