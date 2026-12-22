#include "bof3/world/area03004_internal.h"

/* @behavior increments byte 9 of the slideWork record published at the scratchpad cursor
 * 0x1F800044 and redraws the AREA030 panel at the origin 0x6C - 0x50 * that
 * slideCount through renderCompactPanel; once the slideCount reaches 5 it
 * restarts it at zero and, while the record byte 6 is clear, advances the
 * shared halfword counter frontPhaseIndexState, otherwise advances the shared step byte
 * frontendStepState and clears the record dispatch byte 3; then the dim tile is
 * appended through appendDimTile, and while that restarted slideCount is
 * nonzero the inset panel rectangle 0x12 - 8 * slideCount and the encoded-text
 * run at y argument 0x15 - 8 * slideCount are submitted through
 * renderFilledInsetBorder and drawEncodedTextAt using
 * the halfword offset-table entry 0x40 on the 0x80010000 main-RAM base.
 * @source 0x801DA2A0
 * @status exact
 * @match 100.00
 * @residual none
 */
void incrementCompactSlideCounters(void) {
    u8 *slideWork;
    u8 slideCount;
    u16 *halfwordCounter;
    u8 *byteCounter;

    scratchpadWorkPointer[9]++;
    renderCompactPanel((s16)(0x6C - scratchpadWorkPointer[9] * 0x50), 0x56);
    slideWork = scratchpadWorkPointer;
    if (slideWork[9] == 5) {
        slideWork[9] = 0;
        slideWork = scratchpadWorkPointer;
        if (slideWork[6] == 0) {
            halfwordCounter = &frontPhaseIndexState;
            *halfwordCounter = *halfwordCounter + 1;
        } else {
            byteCounter = &frontendStepState;
            *byteCounter = *byteCounter + 1;
            slideWork[3] = 0;
        }
    }
    appendDimTile();
    slideCount = scratchpadWorkPointer[9];
    if (slideCount != 0) {
        renderFilledInsetBorder(0x14, (0x12 - slideCount * 8) & 0xFFFE, 0x118, 0x13, 0);
        drawEncodedTextAt(0x1D, (s16)(0x15 - scratchpadWorkPointer[9] * 8), 0, 0xFF,
                      0x80010000u + PSX_PTR(u16, 0x80010000u)[0x40]);
    }
}
