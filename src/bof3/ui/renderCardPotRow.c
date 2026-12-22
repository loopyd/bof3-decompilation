#include "bof3/bof3.h"

/* Shaded-rectangle filler of the resident executable. */
/* @source 0x801AE3F0 @kind function */
extern void drawFramedTexturedPanel(u16 x, u16 y, u32 width, u32 height, u32 shade,
                          u32 clut);

/* Text submitter of the resident executable. */
/* @source 0x8014F800 @kind function */
extern void drawEncodedTextAt(s16 arg0, s16 arg1, s32 arg2, u32 arg3,
                          u32 arg4);

/* Line-text drawer of the resident executable. */
/* @source 0x8014FF0C @kind function */
extern void drawTextBufferAt(s16 arg0, s16 arg1, s32 arg2,
                          const void *arg3);

extern int sprintf(char *buffer, const char *format, ...);

/* Sprite-panel backdrop of this overlay, at 0x801D2FA4. */
extern void drawCardPanelBackdrop(s16 x, s16 y);

/* Shared clut byte of the panels the resident executable paints. */
extern u8 clutBank; /* @source 0x80144952 @kind data */

/* Right-aligned decimal format and the two through four digit formats of the
 * resident executable header. */
extern u8 rightAlignedDecimalFormat[]; /* @source 0x801D0C04 @kind data */
extern u8 stepCounterFormatStrings[]; /* @source 0x801D0C08 @kind data */
extern u8 potCountFormat[]; /* @source 0x801D0C10 @kind data */
extern u8 D_801D0C18[]; /* @source 0x801D0C18 @kind data */

/* Shared text buffer of the commu overlays. */
extern u8 D_80145AD4[]; /* @source 0x80145AD4 @kind data */

/* Shared pot amount word of this overlay. */
extern s32 D_801DB07C; /* @source 0x801DB07C @kind data */

/* Pot caption and trailing one-byte marker cells of this overlay. */
extern u8 D_801DACB0[]; /* @source 0x801DACB0 @kind data */
extern u8 D_801DACB4[]; /* @source 0x801DACB4 @kind data */

/* @source 0x801D32A0
 * @behavior Draws one numeric card row at (x, y) with a width selected by the
 *           kind byte: it paints the 0x6A by 0x28 backing rectangle at (x plus
 *           1, y plus 1) through drawFramedTexturedPanel with shade 0x80 and clut byte
 *           0x80144952, draws the panel backdrop through drawCardPanelBackdrop
 *           and submits the Pot caption at (x plus 0x2C, y plus 7) through
 *           drawEncodedTextAt with mask 3. The signed word at 0x801DB07C is then
 *           formatted into the shared buffer at 0x80145AD4: kind 2 uses the
 *           two-digit format and right edge x plus 0x3E when the value is
 *           below ten, kind 3 the three-digit format and x plus 0x36 when
 *           below one hundred, kind 4 the four-digit format and x plus 0x2E
 *           when below one thousand, and every other case the right-aligned
 *           format at x plus 0x16. The text is drawn at y plus 0x18 through
 *           drawTextBufferAt and the one-byte cell at 0x801DACB4 is submitted at
 *           (x plus 0x4E, y plus 0x18) through drawEncodedTextAt with mask 1.
 *           Nothing is returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderCardPotRow(s16 x, s16 y, u8 kind) {
  drawFramedTexturedPanel((u16)(x + 1), (u16)(y + 1), 0x6A, 0x28, 0x80, clutBank);
  drawCardPanelBackdrop((s16)x, (s16)y);
  drawEncodedTextAt((s16)(x + 0x2C), (s16)(y + 7), 0, 3, (u32)D_801DACB0);
  switch (kind) {
  case 2:
    if (D_801DB07C < 10) {
      sprintf((char *)D_80145AD4, (char *)stepCounterFormatStrings, D_801DB07C);
      drawTextBufferAt((s16)(x + 0x3E), (s16)(y + 0x18), 0, D_80145AD4);
    } else {
      sprintf((char *)D_80145AD4, (char *)rightAlignedDecimalFormat,
              D_801DB07C);
      drawTextBufferAt((s16)(x + 0x16), (s16)(y + 0x18), 0, D_80145AD4);
    }
    break;
  case 3:
    if (D_801DB07C < 100) {
      sprintf((char *)D_80145AD4, (char *)potCountFormat, D_801DB07C);
      drawTextBufferAt((s16)(x + 0x36), (s16)(y + 0x18), 0, D_80145AD4);
    } else {
      sprintf((char *)D_80145AD4, (char *)rightAlignedDecimalFormat,
              D_801DB07C);
      drawTextBufferAt((s16)(x + 0x16), (s16)(y + 0x18), 0, D_80145AD4);
    }
    break;
  case 4:
    if (D_801DB07C < 1000) {
      sprintf((char *)D_80145AD4, (char *)D_801D0C18, D_801DB07C);
      drawTextBufferAt((s16)(x + 0x2E), (s16)(y + 0x18), 0, D_80145AD4);
    } else {
      sprintf((char *)D_80145AD4, (char *)rightAlignedDecimalFormat,
              D_801DB07C);
      drawTextBufferAt((s16)(x + 0x16), (s16)(y + 0x18), 0, D_80145AD4);
    }
    break;
  default:
    sprintf((char *)D_80145AD4, (char *)rightAlignedDecimalFormat,
            D_801DB07C);
    drawTextBufferAt((s16)(x + 0x16), (s16)(y + 0x18), 0, D_80145AD4);
    break;
  }
  drawEncodedTextAt((s16)(x + 0x4E), (s16)(y + 0x18), 0, 1, (u32)D_801DACB4);
}
