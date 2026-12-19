#include "bof3/world/area03004_internal.h"

/* @behavior issues the fixed five-argument panel request, then draws one selected
 * encoded-text run selected by the scratch byte at +0x4B through the 12-byte
 * entry table 0x801E1E78, with a fixed vertical argument of 20.
 * @source 0x801D3824
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFixedSelectedMessage(void) {
  u8* cursor;
  u8 messageIndex;

  renderFilledInsetBorder(20, 18, 280, 19, 0);
  cursor = (u8*)scratchpadWorkPointer;
  messageIndex = cursor[0x4Bu];
  drawEncodedTextAt(29, 20, 0, panelMessageEntryTable[messageIndex].byte_00, panelMessageEntryTable[messageIndex].word_04);
}
