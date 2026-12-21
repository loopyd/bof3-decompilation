#include "bof3/bof3.h"
#include "gpu/prim.h"
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* Shared frame counter. @source 0x80143E6C @kind unknown */
extern s32 D_80143E6C;

void func_801AFFD8(const void* arg0, void* arg1, void* arg2);
void func_801AFF04(const void* arg0, void* arg1);
void seedTrianglePrimitive(void* arg0); /* @source 0x8017A97C */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */

/* @source 0x801F81D4
 * @behavior Emits one translucent radial disc for the work record it receives.
 * The record carries the three-word point at +0x0C, which func_801AFF04
 * projects into the local screen pair; the body seeds the first halfword of a
 * local size pair with 0x20 and hands that pair with the same point to
 * func_801AFFD8, so the converted extent lands in the second local pair. The
 * radius is that extent plus the low bit of the shared frame counter at
 * 0x80143E6C. The loop then runs sixteen iterations of one semi-transparent
 * POLY_G3 emission at the primitive cursor: vertex 0 is the projected point,
 * vertex 1 is that point offset by the radius rotated through mathCosineFixed
 * and mathSineFixed at the running phase, and vertex 2 repeats it at the phase
 * plus 0x100, both products shifted down by twelve. The phase advances by 0x100
 * per pass, closing one 0x1000 turn at the sixteenth triangle. The first color
 * triplet takes the record byte at +0x03 in all three channels and the other
 * two triplets stay black. Each packet is appended through GpuAppendPrim
 * under allocation class 1 with the 0x1C-byte POLY_G3 size. It takes the record
 * in $a0, returns nothing, and keeps a 0x40-byte frame for $ra, $s0-$s4 and the
 * three 8-byte scratch pairs.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderDiscAroundPoint(u8* record) {
  POLY_G3* prim;
  u16 sxy[4];
  u16 dxy[4];
  u16 screen[4];
  s16 radius;
  s32 phase;
  u16 angle;

  sxy[0] = 0x20;
  func_801AFFD8(record + 0xC, sxy, dxy);
  func_801AFF04(record + 0xC, screen);
  radius = dxy[0] + (D_80143E6C & 1);
  phase = 0;
  do {
    prim = (POLY_G3*)g_PrimCursor;
    seedTrianglePrimitive(prim);
    SetSemiTrans(prim, 1);
    angle = phase;
    prim->x0 = screen[0];
    prim->y0 = screen[1];
    prim->x1 = screen[0] + ((radius * mathCosineFixed(angle)) >> 12);
    prim->y1 = screen[1] + ((radius * mathSineFixed(angle)) >> 12);
    phase += 0x100;
    angle = phase;
    prim->x2 = screen[0] + ((radius * mathCosineFixed(angle)) >> 12);
    prim->y2 = screen[1] + ((radius * mathSineFixed(angle)) >> 12);
    prim->r0 = prim->g0 = prim->b0 = record[3];
    prim->r2 = prim->g2 = prim->b2 = 0;
    prim->r1 = prim->g1 = prim->b1 = 0;
    GpuAppendPrim(1, 0x1C);
  } while (angle < 0x1000);
}
