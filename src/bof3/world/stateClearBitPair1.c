#include "bof3/bof3.h"

extern u8 scenarioWindowState;

/* @source 0x801F43C0
 * @behavior Overlay handler: clears the middle-low bit pair (bits 3 and 2,
 * mask 0xF3) of the shared state byte at 0x80146865 and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClearBitPair1(void) {
  u8* shared_byte = &scenarioWindowState;

  *shared_byte &= 0xF3u;
}
