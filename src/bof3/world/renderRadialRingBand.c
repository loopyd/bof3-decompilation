#include "bof3/bof3.h"
#include "gpu/prim.h"

void appendRenderPrim(u32 ot_index, u32 primitive_size);
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* @source 0x801F3AB0
 * @behavior Draws one shaded radial ring band around the passed centre pair
 *           with the passed base radius and shade byte. For each of the sixty-
 *           four sectors of the 0x1000 fixed-point turn it emits two 0x24-byte
 *           semi-transparent Gouraud quads at ordering table index 4: the first
 *           spans the band between radius plus 2 in black and radius in the
 *           passed shade, the second spans the band between radius in the shade
 *           and radius minus 8 in black. Every vertex offsets the centre pair by
 *           the shared fixed-point phase helpers mathSineFixed and
 *           mathCosineFixed scaled by that band radius and divided by 0x1000.
 *           Takes the centre x and y, the base radius and the shade and returns
 *           nothing; the 0x40-byte frame keeps $ra and $s0-$s7 plus $fp over the
 *           calls.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRadialRingBand(
    s32 x, s32 y, s32 radius, s32 shade) {
  POLY_G4* prim;
  s32 i;
  s32 angle;

  i = 0;
  do {
    prim = (POLY_G4*)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    angle = i << 6;
    prim->x0 = x + mathSineFixed(angle) * (radius + 2) / 0x1000;
    prim->y0 = y + mathCosineFixed(angle) * (radius + 2) / 0x1000;
    prim->x1 = x + mathSineFixed((i + 1) << 6) * (radius + 2) / 0x1000;
    prim->y1 = y + mathCosineFixed((i + 1) << 6) * (radius + 2) / 0x1000;
    prim->x2 = x + mathSineFixed(angle) * radius / 0x1000;
    prim->y2 = y + mathCosineFixed(angle) * radius / 0x1000;
    prim->x3 = x + mathSineFixed((i + 1) << 6) * radius / 0x1000;
    prim->y3 = y + mathCosineFixed((i + 1) << 6) * radius / 0x1000;
    prim->r0 = 0;
    prim->g0 = 0;
    prim->b0 = 0;
    prim->r1 = 0;
    prim->g1 = 0;
    prim->b1 = 0;
    prim->r2 = shade;
    prim->g2 = shade;
    prim->b2 = shade;
    prim->r3 = shade;
    prim->g3 = shade;
    prim->b3 = shade;
    appendRenderPrim(4, 0x24);

    prim = (POLY_G4*)g_PrimCursor;
    SetPolyG4(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = x + mathSineFixed(angle) * radius / 0x1000;
    prim->y0 = y + mathCosineFixed(angle) * radius / 0x1000;
    prim->x1 = x + mathSineFixed((i + 1) << 6) * radius / 0x1000;
    prim->y1 = y + mathCosineFixed((i + 1) << 6) * radius / 0x1000;
    prim->x2 = x + mathSineFixed(angle) * (radius - 8) / 0x1000;
    prim->y2 = y + mathCosineFixed(angle) * (radius - 8) / 0x1000;
    prim->x3 = x + mathSineFixed((i + 1) << 6) * (radius - 8) / 0x1000;
    prim->y3 = y + mathCosineFixed((i + 1) << 6) * (radius - 8) / 0x1000;
    prim->r0 = shade;
    prim->g0 = shade;
    prim->b0 = shade;
    prim->r1 = shade;
    prim->g1 = shade;
    prim->b1 = shade;
    prim->r2 = 0;
    prim->g2 = 0;
    prim->b2 = 0;
    prim->r3 = 0;
    prim->g3 = 0;
    prim->b3 = 0;
    appendRenderPrim(4, 0x24);
    i++;
  } while (i < 0x40);
}
