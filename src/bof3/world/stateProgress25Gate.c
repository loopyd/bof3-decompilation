#include "bof3/world/area02813_internal.h"

/* @behavior gates on the scenario progress byte: at progress 0x19 it increments
 * the byte at offset 1 of the record held in scratchpad cell 0x1F800044;
 * otherwise it hands that record's 0x2E halfword to drawTrailGouraudRing, refreshes
 * the sprite slots, then advances the halfword by 0x40 and clamps it to 0x400.
 * @source 0x801F2C80
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateProgress25Gate(void) {
  Area028SpriteSlot* slot;

  if (g_ScenarioProgress == 0x19) {
    slot = scratchpadWorkPointer;
    slot->unk_01++;
  } else {
    drawTrailGouraudRing(scratchpadWorkPointer->unk_2e);
    refreshSpriteSlots();
    slot = scratchpadWorkPointer;
    slot->unk_2e += 0x40;
    if (slot->unk_2e >= 0x400) {
      slot->unk_2e = 0x400;
    }
  }
}
