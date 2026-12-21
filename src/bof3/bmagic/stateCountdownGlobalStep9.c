#include "bof3/bof3.h"

extern void clearQueuedSlotState(void); /* @source 0x801E5988 */
extern u8 *D_1F800044; /* @source 0x1F800044 @kind data */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind data */

/* @source 0x801EF0BC
 * @behavior Decrements scratchpad work-object byte 9 modulo 256. When the
 * resulting byte is zero, decrements byte 0xB of the shared record reached
 * through 0x801EB4E0 and calls the helper at 0x801E5988. The handler table
 * based at 0x801F125C holds this entry at 0x801F1274. Takes no arguments and
 * returns nothing. The original 92-byte span compared equal to
 * magic110/03 at 0x801EF93C; its source supplied the statement shape.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateCountdownGlobalStep(void) {
    if (--D_1F800044[0x09] == 0) {
        battleCurrentLocalWork[0x0B]--;
        clearQueuedSlotState();
    }
}
