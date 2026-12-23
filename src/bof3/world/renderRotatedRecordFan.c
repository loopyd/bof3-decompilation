#include "bof3/bof3.h"

extern u32 D_80143E6C;
extern u8* g_PrimCursor;
void linkGridPrimitive(s32 x, s32 y, s32 kind, s32 size); /* @source 0x80155A08 */
void func_801AFF04(const void* arg0, void* arg1);
void func_801AFFD8(const void* arg0, void* arg1, void* arg2);
void seedTrianglePrimitive(void* arg0); /* @source 0x8017A97C */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* @source 0x801F2FEC
 * @behavior Rotated fan emitter of one work record. It installs the 4-bit
 *           texture page GetTPage(0, 1, 0x3C0, 0) on the primitive cursor
 *           through SetDrawMode with dtd 1 and dfe 0, links that 0xC-byte
 *           draw-mode packet through linkGridPrimitive with the position pair of
 *           the three-word point passed in $a0 and kind 0, projects the same
 *           point through func_801AFF04 into a local screen pair, converts the
 *           signed extent pair width/height through func_801AFFD8 into a local
 *           delta pair and adds the low bit of the shared frame counter
 *           0x80143E6C to both delta halfwords. It then runs sixteen iterations
 *           of one semi-transparent POLY_G3 at g_PrimCursor seeded through
 *           0x8017A97C: vertex 0 is the projected point; for vertex 1 the body
 *           scales the delta pair by the cosine and sine of the running phase
 *           shifted right 12, rotates that pair by the unsigned heading passed
 *           in $a3 through four 0x801782FC/0x801783C8 calls and places vertex
 *           1; it then advances the phase by 0x100, rebuilds the delta pair
 *           and places vertex 2 the same way. The three colour bytes of vertex
 *           0 take the first stack shade byte and those of vertices 1 and 2 the
 *           second, and each 0x1C-byte packet is linked through linkGridPrimitive
 *           with the same position pair, kind 0 and size 0x1C. It takes six
 *           arguments - the point pointer, two signed extents, the unsigned
 *           heading and the two shades - returns nothing, and writes no state
 *           outside the packets it emits through the cursor.
 *
 * Name evidence: the draw-mode install, the shared projection, the
 *        0x801AFFD8 extent conversion, the 0x8017A97C seed and the sixteen
 *        0x100-step phase iterations of a rotated scaled ellipse fan over the
 *        projected point are the same role as the exact sibling
 *        renderRotatedEllipseFan of emi/scenario/sce15ef3/00, while this
 *        body's own bytes carry the record heading as the rotation, the
 *        record extents as its size pair, the constant shades 0x80 and 0 and
 *        the linkGridPrimitive links at the record position pair; the stepper
 *        0x801F2EC4 calls it once for every occupied record it walks, which
 *        fixes the record-fan role.
 *
 * Shape evidence: the body opens on its own prologue and closes on jr $ra
 *        inside its declared boundary, so the data and carve levers are
 *        declined, and a byte scan of out/binaries finds its 0x334-byte span
 *        only at offset 0x3EC of this target's own binary, so the clone lever
 *        is declined. The statement order, the four array locals and the
 *        sixteen-step do-while follow the exact renderRotatedEllipseFan at
 *        0x801D1FF8 of emi/scenario/sce15ef3/00; the image-settings prefix and
 *        the linkGridPrimitive links follow the exact renderProjectedDotTile at
 *        0x801F3468 of emi/world03/area120/13, and both of those spans differ
 *        in their carried literals, so they are shape evidence only.
 *
 * @status partial
 * @match 93.66
 * @residual 192/205 instructions, 816 vs 820 bytes. The counter reuses width's
 *           $s2 instead of $s7, leaving shade0 in $s7 rather than $s8. The
 *           save/restore slots differ and the increment uses a temporary
 *           after linkGridPrimitive instead of updating $s7 before the call.
 */
void renderRotatedRecordFan(
    u8* point, s16 width, s16 height, u16 rotation, u8 shade0, u8 shade1) {
  POLY_G3* prim;
  u16 screen[4];
  u16 sxy[4];
  u16 dxy[4];
  s16 offset[4];
  u8 scratch[0x20];
  u16 angle;
  s32 phase;
  u8 i;
  u32 heading;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x3C0, 0), 0);
  linkGridPrimitive(*(s32*)point, *(s32*)(point + 4), 0, 0xC);
  func_801AFF04(point, screen);
  sxy[0] = width;
  sxy[1] = height;
  func_801AFFD8(point, sxy, dxy);
  phase = 0;
  heading = rotation;
  i = 0;
  dxy[0] += D_80143E6C & 1;
  dxy[1] += D_80143E6C & 1;
  do {
    prim = (POLY_G3*)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = screen[0];
    prim->y0 = screen[1];
    angle = phase;
    offset[0] = ((s16)dxy[0] * mathCosineFixed(angle)) >> 12;
    offset[1] = ((s16)dxy[1] * mathSineFixed(angle)) >> 12;
    prim->x1 = screen[0] + ((offset[0] * mathCosineFixed(heading) -
        offset[1] * mathSineFixed(heading)) >> 12);
    prim->y1 = screen[1] + ((offset[0] * mathSineFixed(heading) +
        offset[1] * mathCosineFixed(heading)) >> 12);
    phase += 0x100;
    angle = phase;
    offset[0] = ((s16)dxy[0] * mathCosineFixed(angle)) >> 12;
    offset[1] = ((s16)dxy[1] * mathSineFixed(angle)) >> 12;
    prim->x2 = screen[0] + ((offset[0] * mathCosineFixed(heading) -
        offset[1] * mathSineFixed(heading)) >> 12);
    prim->y2 = screen[1] + ((offset[0] * mathSineFixed(heading) +
        offset[1] * mathCosineFixed(heading)) >> 12);
    prim->r0 = shade0;
    prim->g0 = shade0;
    prim->b0 = shade0;
    prim->r1 = shade1;
    prim->g1 = shade1;
    prim->b1 = shade1;
    prim->r2 = shade1;
    prim->g2 = shade1;
    prim->b2 = shade1;
    linkGridPrimitive(*(s32*)point, *(s32*)(point + 4), 0, 0x1C);
  } while (++i < 16);
}
