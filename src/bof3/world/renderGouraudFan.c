#include "bof3/bof3.h"
#include "gpu/prim.h"

void seedTrianglePrimitive(void* arg0); /* @source 0x8017A97C */
s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
void appendRenderPrim(u32 ot_index, u32 primitive_size); /* @source 0x8014E5A0 @kind function */

/* @source 0x801F36DC
 * @behavior Emits a semi-transparent Gouraud fan of 32 POLY_G3 triangles
 * centered at the signed screen pair passed in the first two arguments with the
 * signed radius scale passed in the third argument. It first requests the
 * texture page GetTPage(0, 1, 0x3C0, 0), installs it through SetDrawMode on
 * g_PrimCursor with dfe 0 and dtd 1 and queues the 0xC-byte draw-mode primitive
 * through GpuAppendPrim at ordering-table index 1. At each pass it loads
 * g_PrimCursor, seeds the primitive through seedTrianglePrimitive, turns
 * semi-transparency on, writes the centre vertex and the two arc vertices
 * sampled through mathCosineFixed and mathSineFixed at the current angle and the
 * angle advanced by 0x80 with a 16-bit wrap and a signed multiply shifted by
 * 12, fills the centre vertex with 0x80 in all three channels and the arc
 * vertices with zero, queues the 0x1C-byte primitive through GpuAppendPrim at
 * ordering-table index 1 and repeats while the advanced angle is below 0x1000.
 * Takes three arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void renderGouraudFan(s16 arg0, s16 arg1, s16 arg2) {
  s32 temp_lo_1;
  s32 temp_lo_2;
  s32 wrapped;
  s32 next;
  s32 angle;
  u8* primitive;

  SetDrawMode((DR_MODE*)g_PrimCursor, 0, 1, GetTPage(0, 1, 0x3C0, 0), 0);
  GpuAppendPrim(1u, 0x0Cu);
  angle = 0;
  do {
    primitive = g_PrimCursor;
    seedTrianglePrimitive(primitive);
    SetSemiTrans(primitive, 1);
    {
      u16 current = angle;

      *(s16*)(primitive + 8) = arg0;
      *(s16*)(primitive + 0x0a) = arg1;
      *(s16*)(primitive + 0x10) =
          arg0 + ((arg2 * mathCosineFixed(current)) >> 12);
      *(s16*)(primitive + 0x12) =
          arg1 + ((arg2 * mathSineFixed(current)) >> 12);
    }
    next = angle + 0x80;
    wrapped = next & 0xffff;
    temp_lo_1 = arg2 * mathCosineFixed(wrapped);
    angle = next;
    *(s16*)(primitive + 0x18) = arg0 + (temp_lo_1 >> 12);
    next = mathSineFixed(wrapped);
    temp_lo_2 = arg2 * next;
    primitive[4] = 0x80;
    primitive[5] = 0x80;
    primitive[6] = 0x80;
    primitive[0x0c] = 0;
    primitive[0x0d] = 0;
    primitive[0x0e] = 0;
    primitive[0x14] = 0;
    primitive[0x15] = 0;
    primitive[0x16] = 0;
    *(s16*)(primitive + 0x1a) = arg1 + (temp_lo_2 >> 12);
    GpuAppendPrim(1, 0x1c);
  } while (wrapped < 0x1000u);
}
