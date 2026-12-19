#include "bof3/bof3.h"

extern u8 scenarioWindowState;

/* @source 0x801F43DC
 * @behavior Overlay handler: clears the middle-high bit pair (bits 5 and 4,
 * mask 0xCF) of the shared state byte at 0x80146865 and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClearBitPair2(void) {
  u8* shared_byte = &scenarioWindowState;

  *shared_byte &= 0xCFu;
}
