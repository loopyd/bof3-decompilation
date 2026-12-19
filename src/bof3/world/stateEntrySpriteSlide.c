#include "bof3/world/area03004_internal.h"

void renderEntryCounterRow(void);

/* @source 0x801D4C84
 * @behavior increments work byte 9 and slides the selected entry sprite left
 * or right according to work byte 8, using the 0xFF unavailable-entry sentinel.
 * Draws the entry panels, header and mode indicators. At count 4, copies work
 * halfword 0x3C to 0x3E and advances state byte 1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateEntrySpriteSlide(void) {
  u8* step;
  u8* entry;
  u8* sprite;
  u8* mode;
  u8* state;
  s16 index;
  u32 amount;
  u32 mask;

  step = scratchpadWorkPointer;
  step[9]++;
  submitPanelPair(0, 78);
  entry = scratchpadWorkPointer;
  index = FIELD_REF(s16, entry, 0x3E);
  amount = entryAvailabilityTable[index];
  if (amount != 0) {
    renderSlidingAmountSummary((u8)index, amount, 0);
  } else {
    renderSlidingAmountSummary(255, 0, 0);
  }
  sprite = scratchpadWorkPointer;
  if (sprite[8] == 0) {
    s16 slide_index = FIELD_REF(s16, sprite, 0x3E);

    if (entryAvailabilityTable[slide_index] != 0) {
      configureSpriteClut((s16)(128 - sprite[9] * 48), 91, (u8)slide_index);
    } else {
      configureSpriteClut((s16)(128 - sprite[9] * 48), 91, 255);
    }
  } else {
    s16 slide_index = FIELD_REF(s16, sprite, 0x3E);

    if (entryAvailabilityTable[slide_index] != 0) {
      configureSpriteClut((s16)(128 + sprite[9] * 48), 91, (u8)slide_index);
    } else {
      configureSpriteClut((s16)(128 + sprite[9] * 48), 91, 255);
    }
  }
  renderSummaryThresholdIcons(176, 156);
  renderSpriteOptionalIndexed(8, 148, 0xFFFF);
  renderEntryCounterRow();
  WORLD00_AREA030_DRAW_HEADER_AND_STATUS(mode, mask);
  state = scratchpadWorkPointer;
  if (state[9] == 4) {
    FIELD_REF(u16, state, 0x3E) = FIELD_REF(u16, state, 0x3C);
    state[1]++;
  }
}
