#include "bof3/bof3.h"

/* Engine primitive helpers the overlay emitter calls. */
extern void SetPolyG4(POLY_G4 *prim); /* @source 0x8017A9CC */

/* Primitive append helper of the resident executable. */
extern void appendRenderPrim(s32 ot_index,
                             s32 packet_size); /* @source 0x8014E5A0 */

/* Shared primitive cursor the overlay emitters draw through. */
extern u8 *g_PrimCursor; /* @source 0x8014598C @kind bss */

/* The four-entry channel palette of this overlay: one byte per red, green and
 * blue channel of each entry, red, green, blue and cyan in table order. */
typedef struct {
  u8 rgb[4][3];
} Commu0208ChannelPalette;

extern Commu0208ChannelPalette decorationCoordTable; /* @source 0x801D0C30 @kind data */

/* @source 0x801D851C
 * @behavior Emits one coloured bar of the record stat panel at the shared
 *           primitive cursor, width pixels wide and four pixels tall. It copies
 *           the four-entry channel palette at 0x801D0C30 into a local and takes
 *           the entry the channel byte selects: entry 0 is red, 1 green, 2 blue
 *           and 3 cyan, one byte per channel. With brightness 0x80 it stamps
 *           the cursor through SetPolyG4 and writes two 0x24-byte gouraud
 *           quads: the first spans (x, y) to (x + width, y + 2) with its top
 *           edge at a quarter of the selected colour and its bottom edge at the
 *           full colour, and the second spans (x, y + 2) to (x + width, y + 4)
 *           with its top edge at the full colour and its bottom edge at a
 *           quarter of it. Each quad repeats the first vertex pair's x on the
 *           second pair, and appendRenderPrim appends it at ordering-table slot
 *           1. Nothing is returned.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawGradientBar(s16 x, s16 y, s32 width, u8 channel) {
  Commu0208ChannelPalette palette;
  POLY_G4 *prim;
  u8 *rgb;
  u32 brightness;

  palette = decorationCoordTable;
  brightness = 0x80;
  prim = (POLY_G4 *)g_PrimCursor;
  SetPolyG4(prim);
  prim->x0 = x;
  prim->x1 = x + width;
  prim->y0 = y;
  prim->y1 = y;
  prim->y2 = y + 2;
  prim->y3 = prim->y2;
  prim->x2 = prim->x0;
  prim->x3 = prim->x1;
  rgb = palette.rgb[channel];
  prim->r2 = rgb[0] * brightness;
  prim->g2 = rgb[1] * brightness;
  prim->b2 = rgb[2] * brightness;
  prim->r0 = prim->r2 >> 2;
  prim->g0 = prim->g2 >> 2;
  prim->b0 = prim->b2 >> 2;
  prim->r3 = prim->r2;
  prim->g3 = prim->g2;
  prim->b3 = prim->b2;
  prim->r1 = prim->r0;
  prim->g1 = prim->g0;
  prim->b1 = prim->b0;
  appendRenderPrim(1, 0x24);

  prim = (POLY_G4 *)g_PrimCursor;
  SetPolyG4(prim);
  prim->x0 = x;
  prim->y0 = y + 2;
  prim->x1 = x + width;
  prim->y1 = y + 2;
  prim->x2 = prim->x0;
  prim->y2 = y + 4;
  prim->x3 = prim->x1;
  prim->y3 = y + 4;
  prim->r0 = rgb[0] * brightness;
  prim->g0 = rgb[1] * brightness;
  prim->b0 = rgb[2] * brightness;
  prim->r2 = prim->r0 >> 2;
  prim->g2 = prim->g0 >> 2;
  prim->b2 = prim->b0 >> 2;
  prim->r1 = prim->r0;
  prim->g1 = prim->g0;
  prim->b1 = prim->b0;
  prim->r3 = prim->r2;
  prim->g3 = prim->g2;
  prim->b3 = prim->b2;
  appendRenderPrim(1, 0x24);
}
