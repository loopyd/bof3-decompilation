#include "bof3/world/area03004_internal.h"

/* @behavior draws the AREA030 panel combination for the shared 0x44/0x4E
 * origin through renderInsetPanel; when the shared pad state word GAME_FRONT_PAD_STATE
 * shares a bit with the pressed-button masks confirmPadMaskState / padCancelMaskState it
 * advances byte 3 of the work record published at the scratchpad cursor
 * 0x1F800044; then appends the dim tile through appendDimTile.
 * @source 0x801DA498
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderPanelInputMask(void) {
    renderInsetPanel(0x44, 0x4E);
    if (GAME_FRONT_PAD_STATE & (confirmPadMaskState | padCancelMaskState)) {
        u8 *work = scratchpadWorkPointer;
        work[3]++;
    }
    appendDimTile();
}
