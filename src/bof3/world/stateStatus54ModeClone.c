#include "bof3/bof3.h"

extern s8 areaMode; /* @source 0x801490C7 @kind unknown */
extern u16 areaStatusCode; /* @source 0x801490A8 @kind unknown */
extern u8 D_801D4285;

/* @source 0x801F3A88
 * @behavior Loads the shared gate byte areaMode and, while that byte is
 * nonzero, stores 0x54 into the shared status halfword areaStatusCode and 6 into the
 * shared mode byte at 0x801D4285; when the gate byte is zero it stores 0xFFFF
 * into areaStatusCode instead and touches nothing else. Takes no arguments and
 * returns nothing; leaf with no frame, and the 0x54 constant is materialised in
 * $v0 and fills the branch delay slot. Second handler in the byte-1 dispatch
 * table to write this status and mode pair.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStatus54ModeClone(void) {
  if (areaMode != 0) {
    areaStatusCode = 0x54;
    D_801D4285 = 6;
  } else {
    areaStatusCode = 0xFFFF;
  }
}
