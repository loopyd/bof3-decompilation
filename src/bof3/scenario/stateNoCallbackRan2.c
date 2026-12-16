#include "bof3/bof3.h"

s32 runWorkTableCallbacks(void);
/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F7B68
 * @behavior Entry 2 of this overlay's three-entry work-state handler table at
 * 0x801FDDB4 (0x801F7A30 / 0x801F7AB0 / this function), which the dispatcher
 * callWorkSubState7 indexes with the work-object byte at scratchpad pointer slot
 * 0x1F800044 + 0x02. It calls runWorkTableCallbacks, the sweeper over the eight
 * 0x1C-byte-stride entries of the 0x800E4800 work table that invokes each live
 * entry's callback from the pointer table at 0x8020DDF0 and returns 1 once at
 * least one callback ran, and, when the low byte of that result is zero (no
 * callback ran), calls the shared 0x80196070 work-area reset that clears
 * work-object bytes 0x00-0x04, including the dispatch byte 0x02. Takes no
 * arguments and returns nothing. The 52-byte body is byte-identical to the
 * already-exact sibling stateNoCallbackRan.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateNoCallbackRan2(void) {
  if ((runWorkTableCallbacks() & 0xFF) == 0) {
    stateClearWorkHead();
  }
}
