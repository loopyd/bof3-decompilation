#include "bof3/bof3.h"

extern s8 areaMode; /* @source 0x801490C7 @kind unknown */
extern u16 areaStatusCode; /* @source 0x801490A8 @kind unknown */
extern u8 handlerIndexState;

/* @source 0x801F3CD4
 * @behavior Loads the shared gate byte areaMode; while that byte is nonzero
 * the handler index byte at 0x801D4286 is set to 3. The shared status halfword
 * areaStatusCode is then stored with 0xFFFF on every path. Takes no arguments and
 * returns nothing; the 0x3 constant is materialised in $v0 and fills the
 * branch delay slot.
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
