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

/* Right-aligned decimal format of the resident executable header. */
extern u8 rightAlignedDecimalFormat[]; /* @source 0x801D0C04 @kind data */

/* Shared cash amount word of the main executable. */
extern s32 partyMoney; /* @source 0x80144F50 @kind data */

/* Shared text buffer of the commu overlays. */
extern u8 D_80145AD4[]; /* @source 0x80145AD4 @kind data */

/* Cash caption and trailing one-byte marker cells of this overlay. */
extern u8 D_801DACA8[]; /* @source 0x801DACA8 @kind data */
extern u8 D_801DACAC[]; /* @source 0x801DACAC @kind data */

/* @source 0x801D3184
 * @behavior Draws the cash row of the card panel at (x, y): paints the
 *           0x6A by 0x28 backing rectangle at (x plus 1, y plus 1) through
 *           drawFramedTexturedPanel with shade 0x80 and clut byte 0x80144952, draws the
 *           panel backdrop through drawCardPanelBackdrop, and submits the
 *           Cash caption at (x plus 0x24, y plus 7) through drawEncodedTextAt
 *           with mask 4. It formats the signed word at 0x80144F50 through
 *           rightAlignedDecimalFormat into the shared buffer at 0x80145AD4 and
 *           draws that text at (x plus 0x16, y plus 0x18) through
 *           drawTextBufferAt, then submits the one-byte cell at 0x801DACAC at
 *           (x plus 0x4E, y plus 0x18) with mask 1. Nothing is returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderCardCashRow(s16 x, s16 y) {
  drawFramedTexturedPanel((u16)(x + 1), (u16)(y + 1), 0x6A, 0x28, 0x80, clutBank);
  drawCardPanelBackdrop((s16)x, (s16)y);
  drawEncodedTextAt((s16)(x + 0x24), (s16)(y + 7), 0, 4, (u32)D_801DACA8);
  sprintf((char *)D_80145AD4, (char *)rightAlignedDecimalFormat,
          partyMoney);
  drawTextBufferAt((s16)(x + 0x16), (s16)(y + 0x18), 0, D_80145AD4);
  drawEncodedTextAt((s16)(x + 0x4E), (s16)(y + 0x18), 0, 1, (u32)D_801DACAC);
}
