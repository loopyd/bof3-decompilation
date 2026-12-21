#include "bof3/ui/sisyou00_internal.h"

/* The original caller zero-extends both coordinates before this call, so this
 * translation unit declares the callsite-observed widths; the EMI-local
 * definition of emitPanelKindSprite keeps its own signed coordinates. */
void emitPanelKindSprite(u16 arg0, u16 arg1, u8 arg2, u8 arg3);
/* The original zero-extends both icon coordinates (andi 0xFFFF); the
 * shared PANEL_ICON_PRIM template keeps its signed coordinates. */
void emitPanelIconPrim(u16 arg0, u16 arg1, s32 arg2, s32 arg3, u16 arg4,
                       u8 arg5);

/* @source 0x801D177C
 * @behavior draws one master-list record of the 164-byte record table at
 *           0x80144968 selected by the entry byte: the record icon kind
 *           through emitPanelKindSprite, the record texture through drawEncodedTextAt,
 *           then three value rows formatted through sprintf into the shared
 *           D_80145AD4 buffer and emitted through drawGlyphString with the
 *           vertical position taken from the record status bits; the
 *           highlight marker selected by the record status word is emitted
 *           through drawStyledTextRun, the record stream at 0x801D3F58 through
 *           drawSpriteRecordTable, the record numeric row through renderEntryValueLine, and
 *           finally the draw mode, the panel primitive append and the icon
 *           primitive whose kind is the icon byte offset by three.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderMasterListRow(u16 x, u16 y, u8 entry, u8 icon) {
  SisyouEntry* record;
  u8* base;
  s16 textX;
  s16 textY;
  u32 value;
  s32 align;

  base = &clutBank;
  drawFramedTexturedPanel((u16)(x + 3), (u16)(y + 3), 0x7D, 0x30, 0, base[0]);
  /* The record base is formed straight from the byte symbol instead of from
   * the loaded copy: the original re-materializes %hi/%lo at the byte load
   * and adds the 0x16 record offset to it after the call, so folding the
   * offset through the pointer local places the address pair too early. */
  record = (SisyouEntry*)(&clutBank + 0x16) + entry;
  emitPanelKindSprite((u16)(x + 0x56), (u16)(y + 2), record->unk_05,
                (u8)((record->status.half >> 6) & 2));
  drawEncodedTextAt((s16)(x + 0x14), (s16)(y + 3), 0, 5, (u32)record);
  sprintf((char*)D_80145AD4, statDecimalFormat, record->unk_06);
  drawGlyphString((s16)(x + 0x16), (s16)(y + 0x17), 0, D_80145AD4);

  if ((record->status.word & 0xA0) == 0xA0) {
    if (D_80143E6C & 0x20) {
      drawStyledTextRun((s16)(x + 0x2E), (s16)(y + 0x17), 1, 0x10, poisonLabel);
    } else {
      drawStyledTextRun((s16)(x + 0x2E), (s16)(y + 0x17), 1, 0x10, confusionLabel);
    }
  } else if (record->status.half & 0x80) {
    drawStyledTextRun((s16)(x + 0x2E), (s16)(y + 0x17), 1, 0x10, poisonLabel);
  } else if (record->status.half & 0x20) {
    drawStyledTextRun((s16)(x + 0x2E), (s16)(y + 0x17), 1, 0x10, confusionLabel);
  }

  value = record->unk_14;
  align = (record->status.half >> 11) & 4;
  if (value < 2U) {
    align = 2;
  }
  sprintf((char*)D_80145AD4, stepCounterFormatStrings, value);
  textX = (s16)(x + 0x16);
  textY = (s16)(y + 0x1F);
  drawGlyphString(textX, textY, align, D_80145AD4);
  sprintf((char*)D_80145AD4, masterListLimitFormat, record->unk_1C);
  drawGlyphString(textX, textY, 0, D_80145AD4);

  align = ((record->unk_1E >> 2) >= record->unk_16) ? 4 : 0;
  if (record->unk_16 == 0) {
    align = 2;
  }
  sprintf((char*)D_80145AD4, stepCounterFormatStrings, record->unk_16);
  textY = (s16)(y + 0x27);
  drawGlyphString(textX, textY, align, D_80145AD4);
  sprintf((char*)D_80145AD4, masterListLimitFormat, record->unk_1E);
  drawGlyphString(textX, textY, 0, D_80145AD4);

  drawSpriteRecordTable(x, y, masterRowPanelTable, 0);
  renderEntryValueLine((u16)(x + 0x14), (u16)(y + 0x12), entry, record->unk_06,
                record->unk_08);
  if (GetGraphType() != 1) {
    GetGraphType();
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 0, 0xF, 0);
  appendRenderPrim(1, 0xC);
  emitPanelIconPrim((u16)(x + 9), (u16)(y + 5), (u8)(icon + 3), 0x1E,
                    (u16)GetClut(0x10, 0x1E0), 0x80);
}
