#include "bof3/ui/sisyou00_internal.h"

/* @source 0x801D1444
 * @behavior draws the 164-byte record of the table at 0x80144968 selected by
 *           the entry byte as a master-summary panel at the (x, y) argument:
 *           the panel rectangle through drawFramedTexturedPanel, the four row-label
 *           textures "Pwr", "Def", "Int" and "Agl" through drawEncodedTextAt with
 *           each row value read from the record and formatted through sprintf
 *           into the shared D_80145AD4 buffer and emitted through
 *           drawGlyphString, the selected badge texture through resolveTextHandle
 *           and func_8016620C once the record badge byte is not 0xFF, and
 *           finally the panel row streams at 0x801D3FE8, 0x801D4014 (once per
 *           each of the sixteen cells at x + cell*8) and 0x801D4020 through
 *           drawSpriteRecordTable.
 * @status partial
 * @match 96.12
 * @residual 198/206 instructions and 820 current bytes versus 824 original; the residual hunks are the badge byte promotion (the original masks the loaded byte with andi v1,a0,0xFF before the 0xFF compare) and the panel-cell loop keeping a second live copy of x (the original copies x with move s2,s3 and uses s2 for the cell address and the final call). No measured clean-C spelling reproduces either one without adding an instruction, truncating the callee argument, or spilling the x parameter out of the 0x48 frame.
 */
void renderMasterSummaryPanel(s32 x, u16 y, u8 entry) {
  SisyouEntry* record;
  u8* base;
  u8* table;
  s32 offset;
  u8 i;

  base = &clutBank;
  drawFramedTexturedPanel((u16)(x + 5), (u16)(y + 3), 0x94, 0x2D, 0, base[0]);

  /* The record table starts 0x16 bytes above the shared record base.  The
   * scaled byte offset is bound to a local first, so the table base keeps its
   * own register and the header offset folds into it in place instead of into
   * the scaled index. */
  offset = entry * sizeof(SisyouEntry);
  table = base + 0x16;
  record = (SisyouEntry*)(table + offset);

  drawEncodedTextAt((s16)(x + 0xB), (s16)(y + 8), 0, 0xFF, (u32)powerLabel);
  sprintf((char*)D_80145AD4, statDecimalFormat, record->unk_20);
  drawGlyphString((s16)(x + 0x30), (s16)(y + 0xA), 0, D_80145AD4);

  drawEncodedTextAt((s16)(x + 0xB), (s16)(y + 0x15), 0, 0xFF, (u32)defenseLabel);
  sprintf((char*)D_80145AD4, statDecimalFormat, record->unk_22);
  drawGlyphString((s16)(x + 0x30), (s16)(y + 0x17), 0, D_80145AD4);

  drawEncodedTextAt((s16)(x + 0x53), (s16)(y + 8), 0, 0xFF, (u32)intelligenceLabel);
  sprintf((char*)D_80145AD4, statDecimalFormat, record->unk_26);
  drawGlyphString((s16)(x + 0x78), (s16)(y + 0xA), 0, D_80145AD4);

  drawEncodedTextAt((s16)(x + 0x53), (s16)(y + 0x15), 0, 0xFF, (u32)agilityLabel);
  sprintf((char*)D_80145AD4, statDecimalFormat, record->unk_24);
  drawGlyphString((s16)(x + 0x78), (s16)(y + 0x17), 0, D_80145AD4);

  if (record->unk_1B != 0xFF) {
    func_8016620C(0, 8, resolveTextHandle(record->unk_1B + 0x111));
    drawEncodedTextAt((s16)(x + 0xB), (s16)(y + 0x22), 0, 0xFF,
                  resolveTextHandle(0x34));
  }

  drawSpriteRecordTable((s16)x, (s16)y, summaryPanelFillTable, 0);

  for (i = 0; i < 16; i++) {
    drawSpriteRecordTable((s16)(x + i * 8), (s16)y, summaryCellSpriteTable, 0);
  }

  drawSpriteRecordTable((s16)x, (s16)y, summaryPanelBackgroundTable, 0);
}
