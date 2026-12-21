#include "bof3/bof3.h"
#include "gpu/prim.h"

/* Scratchpad work-record pointer cell, bound by this target's map. The
 * original re-materialises the cell address and reloads the published pointer
 * once per tint lookup, because the colour stores between them may alias the
 * cell. */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind unknown */

/* Three-byte tint record run at 0x801F4D5C, the head of this overlay's
 * textbin data row: the original scales the work record's byte +0x06 by three
 * and reads the three bytes as one colour, so the entries are three bytes
 * wide with no padding. */
typedef struct World01Area048Tint {
  u8 r;
  u8 g;
  u8 b;
} World01Area048Tint;

/* @source 0x801F4D5C @kind data */
extern World01Area048Tint tableLineColors[];

/* Shared primitive seed helper at 0x8017A97C, called on the fresh cursor
 * primitive of every step before this body writes its fields. */
extern void seedTrianglePrimitive(void* arg0); /* @source 0x8017A97C */

/* Shared phase samplers at 0x801782FC and 0x801783C8: the sine and cosine
 * samples of a 12-bit phase in the fixed-point scale the >> 12 products below
 * undo. */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* Primitive appender of the main executable, called with size class 3 and the
 * 0x1C-byte POLY_G3 packet these triangles occupy. */
extern void appendRenderPrim(u32 sizeClass, u32 primitiveSize); /* @source 0x8014E5A0 */

/* @source 0x801F3274
 * @behavior Emits eight semi-transparent POLY_G3 triangles as a half-turn
 *           tinted fan. Each step reloads the shared primitive cursor
 *           g_PrimCursor, seeds it through seedTrianglePrimitive and turns
 *           semi-transparency on, writes the passed centre pair into the
 *           centre vertex, and lays the two arc vertices on the sine and
 *           cosine of the running phase advanced by 0x100 per step, each
 *           sample scaled by the signed radius through a shift of twelve: the
 *           x coordinate takes mathCosineFixed and the y coordinate
 *           mathSineFixed. The centre vertex carries the three-byte tint of
 *           0x801F4D5C selected by work byte +0x06 times three and the two arc
 *           vertices stay black. The 0x1C-byte packet is appended through
 *           appendRenderPrim at size class 3; the counter is a byte and the
 *           loop repeats eight times. Takes the centre pair, the signed radius
 *           and the unsigned phase, returns nothing and keeps a 0x30-byte
 *           frame with $ra at +0x2C and $s5..$s0 below it.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderTintedGouraudFan(
    s16 centre_x, s16 centre_y, s16 radius, u16 phase) {
  POLY_G3* prim;
  u16 angle;
  u8 i;

  i = 0;
  do {
    prim = (POLY_G3*)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = centre_x;
    prim->y0 = centre_y;
    angle = phase;
    prim->x1 = centre_x + ((radius * mathCosineFixed(angle)) >> 12);
    prim->y1 = centre_y + ((radius * mathSineFixed(angle)) >> 12);
    phase += 0x100;
    angle = phase;
    prim->x2 = centre_x + ((radius * mathCosineFixed(angle)) >> 12);
    prim->y2 = centre_y + ((radius * mathSineFixed(angle)) >> 12);
    prim->r0 = tableLineColors[scratchpadWorkPointer[6]].r;
    prim->g0 = tableLineColors[scratchpadWorkPointer[6]].g;
    prim->b0 = tableLineColors[scratchpadWorkPointer[6]].b;
    prim->r1 = 0;
    prim->g1 = 0;
    prim->b1 = 0;
    prim->r2 = 0;
    prim->g2 = 0;
    prim->b2 = 0;
    i++;
    appendRenderPrim(3, 0x1C);
  } while (i < 8);
}
