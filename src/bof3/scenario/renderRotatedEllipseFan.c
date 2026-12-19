#include "bof3/bof3.h"

extern u8* g_PrimCursor; /* @source 0x8014598C @kind bss */
extern u32 D_80143E6C; /* @source 0x80143E6C @kind data */
extern void appendRenderPrim(u8 arg0, u8 arg1); /* @source 0x8014E5A0 @kind function */
extern void func_801AFE18(void* arg0); /* @source 0x801AFE18 @kind function */
extern void func_801AFF04(const void* arg0, void* arg1); /* @source 0x801AFF04 @kind function */
extern void func_801AFFD8(const void* arg0, void* arg1, void* arg2); /* @source 0x801AFFD8 @kind function */
extern void seedTrianglePrimitive(void* arg0); /* @source 0x8017A97C @kind function */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC @kind function */
extern s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 @kind function */

/* @source 0x801D1FF8
 * @behavior Rotated ellipse fan emitter. It fills the 0x20-byte projection
 * scratch through 0x801AFE18, projects the three-word point passed in $a0
 * into a local screen pair through 0x801AFF04, converts the signed extent
 * pair passed in $a1/$a2 at that point through 0x801AFFD8 into a local delta
 * pair, and adds the low bit of the shared frame counter 0x80143E6C to both
 * components of that pair. It then runs sixteen iterations of one
 * semi-transparent POLY_G3 at g_PrimCursor seeded through 0x8017A97C: vertex
 * 0 is the projected point; for vertex 1 the body builds a signed delta pair
 * from the converted extent pair scaled by the cosine and sine of the running
 * phase shifted right 12, rotates that pair by the unsigned angle passed in
 * $a3 through four 0x801782FC/0x801783C8 calls and places vertex 1; it then
 * advances the phase by 0x100, rebuilds the delta pair and places vertex 2,
 * the same way. The first colour triplet takes the stack shade byte in
 * $sp+0x88 in red and green and in blue only when the frame parity bit is
 * set, the other two triplets take the second stack shade byte the same way,
 * and each packet is queued through 0x8014E5A0 with slot 1 and size 0x1C. It
 * returns nothing; its 0x78-byte frame holds the four 8-byte pair slots at
 * $sp+0x10..$sp+0x2F, the 0x20-byte scratch at $sp+0x30 and saves $ra and
 * $s0-$s7.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderRotatedEllipseFan(VECTOR* point, s16 width, s16 height,
    u16 rotation, u8 shade0, u8 shade1) {
  POLY_G3* prim;
  u16 screen[4];
  u16 sxy[4];
  u16 dxy[4];
  s16 offset[4];
  u8 scratch[0x20];
  s32 phase;
  u16 angle;
  u8 parity;
  u8 i;

  func_801AFE18(scratch);
  func_801AFF04(point, screen);
  sxy[0] = width;
  sxy[1] = height;
  func_801AFFD8(point, sxy, dxy);
  phase = 0;
  i = 0;
  parity = D_80143E6C & 1;
  dxy[0] += parity;
  dxy[1] += parity;
  do {
    prim = (POLY_G3*)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    prim->x0 = screen[0];
    prim->y0 = screen[1];
    angle = phase;
    offset[0] = ((s16)dxy[0] * mathCosineFixed(angle)) >> 12;
    offset[1] = ((s16)dxy[1] * mathSineFixed(angle)) >> 12;
    prim->x1 = screen[0] +
        ((offset[0] * mathCosineFixed(rotation) -
             offset[1] * mathSineFixed(rotation)) >> 12);
    prim->y1 = screen[1] +
        ((offset[0] * mathSineFixed(rotation) +
             offset[1] * mathCosineFixed(rotation)) >> 12);
    phase += 0x100;
    angle = phase;
    offset[0] = ((s16)dxy[0] * mathCosineFixed(angle)) >> 12;
    offset[1] = ((s16)dxy[1] * mathSineFixed(angle)) >> 12;
    prim->x2 = screen[0] +
        ((offset[0] * mathCosineFixed(rotation) -
             offset[1] * mathSineFixed(rotation)) >> 12);
    prim->y2 = screen[1] +
        ((offset[0] * mathSineFixed(rotation) +
             offset[1] * mathCosineFixed(rotation)) >> 12);
    prim->r0 = shade0;
    prim->g0 = shade0;
    prim->b0 = parity ? shade0 : 0;
    prim->r1 = shade1;
    prim->g1 = shade1;
    prim->b1 = parity ? shade1 : 0;
    prim->r2 = shade1;
    prim->g2 = shade1;
    prim->b2 = parity ? shade1 : 0;
    appendRenderPrim(1, 0x1C);
    i++;
  } while (i < 16);
}
