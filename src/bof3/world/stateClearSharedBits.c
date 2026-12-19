#include "bof3/bof3.h"

extern u8 scenarioWindowState;

/* @source 0x801F43A4
 * @behavior Overlay handler: clears the low bit pair (bits 1 and 0, mask
 * 0xFC) of the shared state byte at 0x80146865 and returns.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateClearSharedBits(void) {
  u8* shared_byte = &scenarioWindowState;

  *shared_byte &= 0xFCu;
}
