#include "bof3/ui/shop00_internal.h"

/* @source 0x801D7080
 * @behavior clears the 0x40-byte main-RAM text buffer D_80145AD4, then formats
 *           the shop header row through sprintf into that buffer with the
 *           EMI-local format string modeEventIdsTable and the seven digit strings of
 *           the char-pointer table digitGlyphStringTable: the bracketed slot selected by
 *           the byte headerSlotIndexState, then the tens and units halves of the
 *           front-end clock hour byte D_80144FC0, of the minute byte
 *           D_80144FC1 and of the main-RAM level byte partyLevelTable.
 * @status exact
 * @match 100.00
 * @residual none
 */
void formatShopHeaderRow(void) {
  u8 i;

  for (i = 0; i < 0x40; i++) {
    D_80145AD4[i] = 0;
  }
  /* The original reads the hour byte once and reuses its quotient for both
   * halves, but loads the minute and level bytes twice (once per half). Naming
   * the same symbol in both halves of those two pairs lets CSE collapse the
   * second load; the units halves therefore reach the byte through an
   * address-derived byte alias, which reproduces the original's two `lbu`
   * accesses per cell at the same width and with no additional side effects. */
  sprintf((char*)D_80145AD4, modeEventIdsTable, digitGlyphStringTable[headerSlotIndexState],
          digitGlyphStringTable[D_80144FC0 / 10], digitGlyphStringTable[D_80144FC0 % 10],
          digitGlyphStringTable[D_80144FC1 / 10],
          digitGlyphStringTable[PSX_REF(u8, (u32)&D_80144FC1) % 10],
          digitGlyphStringTable[partyLevelTable / 10],
          digitGlyphStringTable[PSX_REF(u8, (u32)&partyLevelTable) % 10]);
}
