#include "bof3/world/area03004_internal.h"

void renderEntryCounterRow(void);

/* @source 0x801D4E70
 * @behavior decrements work byte 9, draws the entry panels and slides the
 * selected entry sprite right or left according to work byte 8. Uses the
 * 0xFF sentinel for an unavailable entry, draws the fixed header and mode
 * indicators, and sets state byte 1 to 8 when the sliding byte reaches zero.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementEntrySpriteSlide(void) {
  u8* step;
  u8* entry;
  u8* sprite;
  u8* mode;
  u8* state;
  s16 index;
  u32 amount;
  u32 mask;

  step = scratchpadWorkPointer;
  index = (s16)(step[9] - 1);
  step[9] = (u8)index;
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
    s16 sprite_index = FIELD_REF(s16, sprite, 0x3E);

    if (entryAvailabilityTable[sprite_index] != 0) {
      configureSpriteClut((s16)(128 + sprite[9] * 48), 91, (u8)sprite_index);
    } else {
      configureSpriteClut((s16)(128 + sprite[9] * 48), 91, 255);
    }
  } else {
    s16 sprite_index = FIELD_REF(s16, sprite, 0x3E);

    if (entryAvailabilityTable[sprite_index] != 0) {
      configureSpriteClut((s16)(128 - sprite[9] * 48), 91, (u8)sprite_index);
    } else {
      configureSpriteClut((s16)(128 - sprite[9] * 48), 91, 255);
    }
  }
  renderSummaryThresholdIcons(176, 156);
  renderSpriteOptionalIndexed(8, 148, 0xFFFF);
  renderEntryCounterRow();
  WORLD00_AREA030_DRAW_HEADER_AND_STATUS(mode, mask);
  state = scratchpadWorkPointer;
  if (state[9] == 0) {
    state[1] = 8;
  }
}
