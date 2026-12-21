#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Shared graphics-type query that selects the draw-mode texture page. */
s32 GetGraphType(void);

extern u8 D_8014832E; /* @source 0x8014832E @kind data */
extern u8 overlayDrawMode; /* @source 0x8014933B @kind data */

/* @source 0x8014E5A0 */
extern void appendRenderPrim(u32 ot_index, u32 primitive_size);

/* Shared work-state reset helper of the shared etc/game payload, outside this
 * payload: it clears the scratchpad work-area flag bytes.
 * @source 0x80196070
 */
extern void stateClearWorkHead(void);

/* @source 0x801F3CB0
 * @behavior Overlay draw handler with two gates. It loads the shared state byte
 *           at 0x8014933B before its frame setup; when that byte reads zero it
 *           calls the shared work-area reset stateClearWorkHead. It then loads
 *           the shared effect-bank byte at 0x8014832E and returns without
 *           touching the GPU when bit 4 reads clear. Otherwise it selects the
 *           draw-mode texture page from the graphics type: GetGraphType is
 *           asked once and an answer of 1 selects 0x225; when that first answer
 *           is not 1 the probe is repeated and an answer of 2 keeps 0x225 while
 *           any other answer selects 0x95. It arms SetDrawMode with the shared
 *           primitive cursor cell g_PrimCursor (0x8014598C) as the DR_MODE
 *           pointer, dfe 0, dtd 1, that texture page and a null fifth argument
 *           passed at $sp+0x10, then appends the 0x0C-byte draw-mode packet to
 *           ordering table slot 7 through appendRenderPrim. The 0x24-byte POLY_G4
 *           reloaded from the same cursor is stamped by SetPolyG4 and has its
 *           semi-transparency bit cleared through SetSemiTrans with zero, then
 *           the quad spans x 0 on the left vertices and 0x140 on the right ones
 *           with y 0 on the top pair and y 0xC8 on the bottom pair; the top pair
 *           is coloured r 0, g 0xC8, b 0xFF and the bottom pair r 0, g 0,
 *           b 0x20. appendRenderPrim then appends the finished quad to ordering
 *           table slot 7 as a 0x24-byte packet. It takes no arguments, returns
 *           nothing and its 0x20-byte frame keeps $ra at 0x1C and $s0 at 0x18
 *           across the four calls.
 *
 * Name evidence: the body draws a 320x200 blue-to-navy gradient Gouraud quad
 * (bright blue 0,0xC8,0xFF at the top, dark blue 0,0,0x20 at the bottom) on the
 * shared primitive cursor, so the name states the rendered effect. No `jal` and
 * no word of the payload names 0x801F3CB0, so it is an overlay entry reached
 * from outside this payload and keeps its argument roles structural.
 *
 * Shape evidence: the 296-byte span was compared byte for byte against every
 * binary under out/binaries and was found once only, at its own offset, so no
 * byte-identical twin exists and the clone lever is declined. From SetSemiTrans
 * through the second append the instructions are word for word those of the
 * exact sibling renderFullSkyNavy (0x801F532C, emi/world03/area145/14), which
 * supplied the draw-mode arming, SetPolyG4/SetSemiTrans pair, coordinate and
 * colour store order and chained colour assignments; this span owns the
 * stateClearWorkHead gate, the 0x8014832E bit-4 guard and the 0xC8 bottom
 * coordinate. The exact sibling renderWhiteTopSized (0x801F6390) carries the
 * same graph-type double probe and append-only statement shape.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderBlueGradientQuad(void) {
  POLY_G4* prim;
  s32 tpage;

  if (overlayDrawMode == 0u) {
    stateClearWorkHead();
  }
  if ((D_8014832E & 4u) == 0u) {
    return;
  }
  if (GetGraphType() == 1) {
    tpage = 0x225;
  } else if (GetGraphType() == 2) {
    tpage = 0x225;
  } else {
    tpage = 0x95;
  }
  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, tpage, 0);
  GpuAppendPrim(7, 0xC);

  prim = (POLY_G4*)g_PrimCursor;
  SetPolyG4(prim);
  SetSemiTrans(prim, 0);
  prim->x0 = 0;
  prim->y0 = 0;
  prim->x1 = 0x140;
  prim->y1 = 0;
  prim->x2 = 0;
  prim->y2 = 0xC8;
  prim->x3 = 0x140;
  prim->y3 = 0xC8;
  prim->r0 = prim->r1 = 0;
  prim->g0 = prim->g1 = 0xC8;
  prim->b0 = prim->b1 = 0xFF;
  prim->r2 = prim->r3 = 0;
  prim->g2 = prim->g3 = 0;
  prim->b2 = prim->b3 = 0x20;
  GpuAppendPrim(7, 0x24);
}
