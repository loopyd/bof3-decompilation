#include "bof3/scenario/scena00_internal.h"

/* @source 0x801F9BD4
 * @behavior Empty primary-state handler: takes no arguments, reads and writes
 * no state and returns immediately. Its address is entry 3 of the overlay-local
 * handler table stageStateCallbacks and, equivalently, entry 0 of the secondary table
 * primaryStateCallbacks, so primary state 0 of the state dispatcher dispatchPrimaryStateHandler has no
 * per-frame work.
 * @status exact
 * @match 100.00
 * @residual none
 */
void noopHandler(void) {
}
