#include "bof3/ui/game00_internal.h"

extern int sprintf(char* buffer, const char* format, ...);

/* @behavior Work-state handler slot 2: when the recordTable slot selected by
 * work byte 0x0B carries an inactive flags byte (bit 0 clear), formats the
 * text buffer itemNameStrings through sprintf(itemNameStrings, "%d", 5), plays cue 5
 * through playMainCue, stores phase 2 into D_80143BB0 and moves the work
 * handler index to 4.
 * @source 0x801AD184
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateReportInactiveCue(void) {
  if ((recordTable[g_game_work->field_0B].flags_00 & 1) == 0) {
    sprintf(itemNameStrings, D_80195F0C, 5);
    playMainCue(5);
    D_80143BB0 = 2;
    g_game_work->field_04 = 4;
  }
}
