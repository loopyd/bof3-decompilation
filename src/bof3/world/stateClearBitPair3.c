#include "bof3/bof3.h"

/* @source 0x80146865 @kind data */
extern u8 scenarioWindowState;

/* @source 0x801F43F8
 * @behavior Clears bits 7 and 6 of the shared byte at 0x80146865,
 * preserving bits 5 through 0 with mask 0x3F.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClearBitPair3(void) {
  u8* shared_byte = &scenarioWindowState;

  *shared_byte &= 0x3Fu;
}
