#include "bof3/bof3.h"

extern u8 uiWorkHeadState; /* @source 0x80148330 @kind data */
extern u8 listPanelStepState; /* @source 0x80148357 @kind data */
extern u8 notePanelRunState; /* @source 0x8014837B @kind data */
extern u8 bateUiState; /* @source 0x8014839F @kind data */

/* @source 0x801D1E34
 * @behavior Clears byte 0x80148330 and sets bytes 0x80148357, 0x8014837B,
 * and 0x8014839F to one.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateResetPanelStates(void)
{
    uiWorkHeadState = 0;
    listPanelStepState = 1;
    notePanelRunState = 1;
    bateUiState = 1;
}
