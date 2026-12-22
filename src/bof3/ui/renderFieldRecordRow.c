#include "bof3/bof3.h"

/* Shaded-rectangle filler of the resident executable. */
/* @source 0x801AE3F0 @kind function */
extern void drawFramedTexturedPanel(u16 x, u16 y, u32 width, u32 height, u32 shade,
                          u32 clut);

/* Text submitter of the resident executable. */
/* @source 0x8014F800 @kind function */
extern void drawEncodedTextAt(s16 arg0, s16 arg1, s32 arg2, u32 arg3,
                          u32 arg4);

/* Sprite-record stream drawer of the resident executable. */
/* @source 0x801AF390 @kind function */
extern void drawSpriteRecordTable(s16 arg0, s16 arg1, const u8 *arg2,
                          u8 arg3);

/* Icon sprite emitter of this overlay, at 0x801D8F8C. */
extern void emitRecordIconSprite(s32 x, s32 y, s32 kind, s32 mode);

/* Shared clut byte of the panels the resident executable paints. */
extern u8 clutBank; /* @source 0x80144952 @kind data */

/* Field record table base and the icon byte at offset five of each record. */
extern u8 characterRecordTable[]; /* @source 0x80144968 @kind data */
extern u8 stampGateRecordId[]; /* @source 0x8014496D @kind data */

/* Card-id work run of this overlay. */
extern u8 D_801DB080[]; /* @source 0x801DB080 @kind data */

/* Sprite-record stream of the field row background. */
extern u8 D_801DAF00[]; /* @source 0x801DAF00 @kind data */

/* @source 0x801D90D8
 * @behavior Draws one field record row at (x, y): paints the 0x7D by 0x2D
 *           backing rectangle at (x plus 3, y plus 3) through drawFramedTexturedPanel
 *           with shade zero and the main-RAM clut byte 0x80144952, then emits
 *           the icon byte at offset five of the 0xA4-byte record at
 *           0x8014496D through emitRecordIconSprite at (x plus 6, y plus 2)
 *           with mode zero. When flag is zero it submits the five-byte text
 *           run at the record base 0x80144968 and otherwise the work run at
 *           0x801DB080 through drawEncodedTextAt at (x plus 0x3B, y plus 0x19)
 *           with mask 5, and finally draws the sprite stream at 0x801DAF00
 *           through drawSpriteRecordTable at (x, y) with mode zero. Nothing is
 *           returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderFieldRecordRow(s32 x, s32 y, u8 record, u8 flag) {
  s32 offset;
  u8 *block;
  u8 *text;
  s32 px;
  s32 py;

  block = &clutBank;
  drawFramedTexturedPanel((u16)(x + 3), (u16)(y + 3), 0x7D, 0x2D, 0, block[0]);
  offset = record * 0xA4;
  emitRecordIconSprite((u16)(x + 6), (u16)(y + 2), stampGateRecordId[offset], 0);
  px = x;
  py = y;
  if ((flag & 0xFF) == 0) {
    text = block + 0x16;
    text += offset;
  } else {
    text = D_801DB080;
  }
  drawEncodedTextAt((s16)(x + 0x3B), (s16)(y + 0x19), 0, 5, (u32)text);
  drawSpriteRecordTable((s16)px, (s16)py, D_801DAF00, 0);
}
