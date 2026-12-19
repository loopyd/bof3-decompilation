#include "bof3/battle/battle03_internal.h"

/* @source 0x801EA9FC
 * @behavior Reads the panel state halfword +0x06 of the state object published at
 * 0x80148648: when it reads -0x16 it clears the panelRingGuardState byte and panel state
 * byte +0x03, otherwise it rewrites that halfword 8 lower. It then forwards the
 * state halfwords +0x04/+0x06 to drawBattlePanelStrip and forwards those
 * same halfwords offset by +4/+3 as signed halfwords, the constant 0, the
 * constant 0xFF, and the +0x04 word of the 0x08-stride UI ring entry selected
 * by the consumer index uiRingHead - 1 to drawEncodedTextAt.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advancePanelRingPrim(void) {
  s16 state;

  state = *(s16*)&((u8*)battlePanelRoot)[6];
  if (state == -0x16) {
    panelRingGuardState = 0;
    ((u8*)battlePanelRoot)[3] = 0;
  } else {
    *(s16*)&((u8*)battlePanelRoot)[6] = state - 8;
  }
  drawBattlePanelStrip(*(s16*)&((u8*)battlePanelRoot)[4], *(s16*)&((u8*)battlePanelRoot)[6]);
  drawEncodedTextAt((s16)(*(u16*)&((u8*)battlePanelRoot)[4] + 4u),
                (s16)(*(u16*)&((u8*)battlePanelRoot)[6] + 3u), 0, 0xffu,
                uiRingEntries[(uiRingHead - 1u) & 0xFu].unk_04);
}
