#include "bof3/world/area03004_internal.h"

/* @behavior increments byte 9 of the work record published at the scratchpad
 * cursor 0x1F800044, redraws the AREA030 panel at the origin 0x44 - 0x50 *
 * that count through renderInsetPanel, and once that count reaches 4 dispatches
 * sound cue 0x102 through queueFrontendCue, arms byte 6 of the record and stores
 * 4 in its dispatch byte 3; the dim tile is appended through appendDimTile
 * last.
 * @source 0x801DA508
 * @status exact
 * @match 100.00
 * @residual none
 */
void incrementPanelSlideLimit(void) {
    u8 *work;

    work = scratchpadWorkPointer;
    work[9] = work[9] + 1;
    renderInsetPanel((s16)(0x44 - scratchpadWorkPointer[9] * 0x50), 0x4E);
    if (scratchpadWorkPointer[9] == 4) {
        queueFrontendCue(0x102);
        scratchpadWorkPointer[6] = 1;
        scratchpadWorkPointer[3] = 4;
    }
    appendDimTile();
}
