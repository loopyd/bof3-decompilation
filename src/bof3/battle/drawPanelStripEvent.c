#include "bof3/battle/battle03_internal.h"

/* @source 0x801EA650
 * @behavior Dispatches the panel task handler selected by state byte +0x03
 * through the three-entry handler table copied off 0x801D0FF8, then forwards the
 * active panel halfwords +0x4/+0x6 to drawBattlePanelStrip and forwards those
 * same halfwords offset by +4/+3 as signed halfwords, the constant 0xFF, and
 * the +0xA byte and +0x4 word of the 0x0C-stride event slot selected by panel
 * byte +0xA to drawEncodedTextAt.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawPanelStripEvent(void) {
  Battle03DispatchTable handlers;

  handlers = panelStripHandlersTable;
  handlers.handlers[((u8*)battlePanelRoot)[3]]();

  drawBattlePanelStrip(FIELD_REF(s16, battlePanelRoot, 4),
                       FIELD_REF(s16, battlePanelRoot, 6));
  drawEncodedTextAt((s16)(FIELD_REF(u16, battlePanelRoot, 4) + 4u),
                (s16)(FIELD_REF(u16, battlePanelRoot, 6) + 3u),
                slotMessages[((u8*)battlePanelRoot)[0xA]].unk_06, 0xffu,
                *(u32*)(void*)&slotMessages[((u8*)battlePanelRoot)[0xA]]);
}
