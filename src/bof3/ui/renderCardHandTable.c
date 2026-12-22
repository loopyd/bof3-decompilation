#include "bof3/bof3.h"

/* Shaded-rectangle filler of the resident executable. */
/* @source 0x801AE3F0 @kind function */
extern void drawFramedTexturedPanel(u16 x, u16 y, u32 width, u32 height, u32 shade,
                          u32 clut);

/* Line-text drawer of the resident executable. */
/* @source 0x8014FF0C @kind function */
extern void drawTextBufferAt(s16 arg0, s16 arg1, s32 arg2,
                          const void *arg3);

/* Aligned text drawer of the resident executable. */
/* @source 0x80150098 @kind function */
extern void drawGlyphString(s16 arg0, s16 arg1, u32 arg2,
                          const u8 *arg3);

extern int sprintf(char *buffer, const char *format, ...);

/* Card board backdrop of this overlay, at 0x801D4910. */
extern void drawCardBoardFrame(s16 x, s16 y);

/* Shared clut byte of the panels the resident executable paints. */
extern u8 clutBank; /* @source 0x80144952 @kind data */

/* Shared text buffer of the commu overlays. */
extern u8 D_80145AD4[]; /* @source 0x80145AD4 @kind data */

/* Dealt card-id work run of this overlay and its following byte cells. */
extern u8 D_801DB080[]; /* @source 0x801DB080 @kind data */
extern u8 D_801DB081[]; /* @source 0x801DB081 @kind data */
extern u8 D_801DB082[]; /* @source 0x801DB082 @kind data */
extern u8 D_801DB083[]; /* @source 0x801DB083 @kind data */
extern u8 D_801DB084[]; /* @source 0x801DB084 @kind data */

/* Selected record ordinal of this overlay, read as a signed byte. */
extern s8 D_801DB0B4; /* @source 0x801DB0B4 @kind data */

/* Two through four digit formats and one digit format of the header. */
extern u8 saveNameFormatStrings[]; /* @source 0x801D0C20 @kind data */
extern u8 D_801D0C24[]; /* @source 0x801D0C24 @kind data */
extern u8 D_801D0C2C[]; /* @source 0x801D0C2C @kind data */

/* Placeholder text runs of the hidden card rows. */
extern u8 D_801DAD60[]; /* @source 0x801DAD60 @kind data */
extern u8 D_801DAD64[]; /* @source 0x801DAD64 @kind data */

/* @source 0x801D4AE0
 * @behavior Draws the card hand table panel at (x, y): paints the 0x52 by 0x7A
 *           backing rectangle with shade zero and clut byte 0x80144952, draws
 *           the card board frame through drawCardBoardFrame and then walks the
 *           eight stride-5 rows of the work run at 0x801DB080 starting at
 *           offset three. Each row writes its three card ids at x plus 6 with
 *           format 0x801D0C24 and its two numeric bytes at x plus 0x2F and x
 *           plus 0x43 with format 0x801D0C20 into the shared buffer at
 *           0x80145AD4, or the placeholder runs 0x801DAD60 and 0x801DAD64 when
 *           the row sits past the signed selected ordinal at 0x801DB0B4, at
 *           y plus 7 plus fourteen per row, with alignment 0, 2 and 1 for
 *           visible rows and 7 for hidden rows. The selected row follows the
 *           mode byte: mode zero uses the placeholders and any other mode uses
 *           the row values. It finally draws the dash run at 0x801D0C2C
 *           through drawGlyphString at (x plus 0x39, y plus 9 plus fourteen per
 *           row) with alignment 0 for visible rows and 7 for hidden rows.
 *           Nothing is returned.
 * @status partial
 * @match 50.94
 * @residual 135 of 241 instructions match at 1060 of 964 bytes. The panel and
 *           board backdrop and the visible, selected and hidden row branches
 *           are present, but the inline offset arithmetic and repeated
 *           sprintf argument setup keep extra stack temporaries in a 0x88
 *           frame against the original 0x58 frame.
 */
void renderCardHandTable(s16 x, s16 y, u8 mode) {
  s32 i;
  s32 offset;
  s8 selected;

  drawFramedTexturedPanel((u16)x, (u16)y, 0x52, 0x7A, 0, clutBank);
  drawCardBoardFrame((s16)x, (s16)y);
  selected = D_801DB0B4;
  for (i = 0; i < 8; i++) {
    offset = i * 5 + 3;
    if (i == selected) {
      if (mode == 0) {
        sprintf((char *)D_80145AD4, (char *)D_801DAD60);
        drawTextBufferAt((s16)(x + 6), (s16)(y + 7 + i * 14), 0, D_80145AD4);
        sprintf((char *)D_80145AD4, (char *)D_801DAD64);
        drawTextBufferAt((s16)(x + 0x2F), (s16)(y + 7 + i * 14), 2,
                      D_80145AD4);
        drawTextBufferAt((s16)(x + 0x43), (s16)(y + 7 + i * 14), 1,
                      D_80145AD4);
      } else {
        sprintf((char *)D_80145AD4, (char *)D_801D0C24,
                D_801DB080[offset], D_801DB081[offset],
                D_801DB082[offset]);
        drawTextBufferAt((s16)(x + 6), (s16)(y + 7 + i * 14), 0, D_80145AD4);
        sprintf((char *)D_80145AD4, (char *)saveNameFormatStrings,
                D_801DB083[offset]);
        drawTextBufferAt((s16)(x + 0x2F), (s16)(y + 7 + i * 14), 2,
                      D_80145AD4);
        sprintf((char *)D_80145AD4, (char *)saveNameFormatStrings,
                D_801DB084[offset]);
        drawTextBufferAt((s16)(x + 0x43), (s16)(y + 7 + i * 14), 1,
                      D_80145AD4);
      }
      drawGlyphString((s16)(x + 0x39), (s16)(y + 9 + i * 14), 0,
                    D_801D0C2C);
    } else if (i < selected) {
      sprintf((char *)D_80145AD4, (char *)D_801D0C24, D_801DB080[offset],
              D_801DB081[offset], D_801DB082[offset]);
      drawTextBufferAt((s16)(x + 6), (s16)(y + 7 + i * 14), 0, D_80145AD4);
      sprintf((char *)D_80145AD4, (char *)saveNameFormatStrings, D_801DB083[offset]);
      drawTextBufferAt((s16)(x + 0x2F), (s16)(y + 7 + i * 14), 2,
                    D_80145AD4);
      sprintf((char *)D_80145AD4, (char *)saveNameFormatStrings, D_801DB084[offset]);
      drawTextBufferAt((s16)(x + 0x43), (s16)(y + 7 + i * 14), 1,
                    D_80145AD4);
      drawGlyphString((s16)(x + 0x39), (s16)(y + 9 + i * 14), 0,
                    D_801D0C2C);
    } else {
      sprintf((char *)D_80145AD4, (char *)D_801DAD60);
      drawTextBufferAt((s16)(x + 6), (s16)(y + 7 + i * 14), 7, D_80145AD4);
      sprintf((char *)D_80145AD4, (char *)D_801DAD64);
      drawTextBufferAt((s16)(x + 0x2F), (s16)(y + 7 + i * 14), 7,
                    D_80145AD4);
      drawTextBufferAt((s16)(x + 0x43), (s16)(y + 7 + i * 14), 7,
                    D_80145AD4);
      drawGlyphString((s16)(x + 0x39), (s16)(y + 9 + i * 14), 7,
                    D_801D0C2C);
    }
  }
}
