#include "bof3/battle/battle03_internal.h"

/* @source 0x801E943C
 * @behavior copies the locally owned three-word dispatch table at 0x801D0FB8,
 * then calls the void(void) entry selected by byte +0x03 of the battle-state
 * object. Original table words are 0x801EAB64, 0x801E949C, and 0x801EAB64.
 * `callD8450WhenIdle` is a target-local void(void) boundary: it supplies its own
 * `a0` before its direct call and does not consume caller-provided arguments.
 * @status exact
 * @match 100.00
 * @residual none
 */
void dispatchIdlePanelCall(void) {
  Battle03DispatchTable handlers;

  handlers = updatePrompt;
  handlers.handlers[((u8*)battlePanelRoot)[3]]();
}
