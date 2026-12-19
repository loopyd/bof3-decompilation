#include "bof3/ui/game00_internal.h"

extern int sprintf(char* buffer, const char* format, ...);

/* @behavior Work-state handler slot 1: reports an inactive recordTable slot through sprintf into itemNameStrings, playMainCue(5), phase 2 and work handler index 4.
 * @source 0x801AD0EC
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateReportInactivePhase(void) {
  u8 phase;

  phase = 2;
  if ((recordTable[g_game_work->field_0B].flags_00 & 1) == 0) {
    sprintf(itemNameStrings, D_80195F0C, 2);
    playMainCue(5);
    D_80143BB0 = phase;
    g_game_work->field_04 = 4;
  }
}
