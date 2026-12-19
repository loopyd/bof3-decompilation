#include "bof3/bof3.h"

extern s8 areaMode; /* @source 0x801490C7 @kind unknown */
extern u16 areaStatusCode; /* @source 0x801490A8 @kind unknown */
extern u8 handlerIndexState;

/* @source 0x801F39E4
 * @behavior Loads the shared gate byte areaMode; while the gate byte is
 * nonzero it sets the handler index byte at 0x801D4286 to 3, and it then stores
 * 0xFFFF into the shared status halfword areaStatusCode. Takes no arguments and
 * returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setHandlerIndex3Gate(void) {
  if (areaMode != 0) {
    handlerIndexState = 3;
  }
  areaStatusCode = 0xFFFF;
}
