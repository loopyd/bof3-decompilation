#include "bof3/bof3.h"

extern u8 uiMode;
extern u8 fairyProgress; /* @source 0x801448EC */
extern u8 fairySlotIndexState; /* @source 0x801448ED */

void releaseFrontendOverlay(void); /* @source 0x8015C058 */

/* @source 0x801F2F1C
 * @behavior Calls the shared overlay release helper at 0x8015C058 and then
 *           writes zero to the three consecutive shared front-end state bytes
 *           at 0x801448EB, 0x801448EC and 0x801448ED. Takes no arguments and
 *           returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * The 56-byte body is byte-identical to the span at 0x801F1684 in
 * emi/etc/commu00/00, payload offset 0x2A84: a cmp of the two extracted
 * payload spans compared equal, including the call word 0x0C057016, so that
 * span supplied the statement order, operand forms and declaration style.
 * The three cleared cells and the called helper all sit in the shared main
 * executable outside either overlay payload, so no image-local address is
 * carried over from the sibling. The immediately following same-target span
 * at 0x801F2F54 reads the middle byte back as a state selector and dispatches
 * on it, which fixes these three cells as the shared state tuple rather than
 * scratch.
 */
void clearUiSelectionState(void) {
  releaseFrontendOverlay();
  uiMode = 0;
  fairyProgress = 0;
  fairySlotIndexState = 0;
}
