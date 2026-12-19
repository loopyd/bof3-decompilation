#include "bof3/scenario/sce10eff_internal.h"
#include "gpu/prim.h"
#include <libgpu.h>
#include <stdlib.h>

/* @behavior builds eight translucent quadrilateral primitives around the
 * current scratchpad screen position from adjacent angular samples, reusing
 * each iteration's second sample as the next iteration's first sample.
 * @source 0x801D240C
 * @status exact
 * @match 100.00
 * @residual none
 */
void emitRadialTranslucentQuads(void) {
  u8* primitive;
  s32* radius;
  s32 phase;
  s32 graph_value;
  u8 color;
  s32 zero;
  s32 i;

  SPAD_REF(s32, 0) = (rand() & 7) + scratchpadWorkPointer->color_0a * 3;

  if (GetGraphType() == 1) {
    graph_value = 0xa5;
  } else if (GetGraphType() == 2) {
    graph_value = 0xa5;
  } else {
    graph_value = 0x35;
  }

  zero = 0;
  SetDrawMode((DR_MODE*)g_PrimCursor, zero, 1, graph_value, 0);
  appendRenderPrim(2, 12);
  i = 0;
  radius = &scratchpadTypeFlagsTable;

  do {
    primitive = g_PrimCursor;
    seedTrianglePrimitive(primitive);
    SetSemiTrans(primitive, 1);

    *(u16*)(primitive + 8) = scratchpadWorkPointer->screen_x_2e;
    *(u16*)(primitive + 10) = scratchpadWorkPointer->screen_y_30;

    phase = i << 9;
    *(u16*)(primitive + 16) = scratchpadWorkPointer->screen_x_2e +
        ((mathSineFixed(phase) * *radius) >> 12);
    *(u16*)(primitive + 18) = scratchpadWorkPointer->screen_y_30 +
        ((mathCosineFixed(phase) * *radius) >> 12);

    i++;
    phase = i << 9;
    *(u16*)(primitive + 24) = scratchpadWorkPointer->screen_x_2e +
        ((mathSineFixed(phase) * *radius) >> 12);
    *(u16*)(primitive + 26) = scratchpadWorkPointer->screen_y_30 +
        ((mathCosineFixed(phase) * *radius) >> 12);

    primitive[4] = scratchpadWorkPointer->color_0a << 3;
    primitive[5] = scratchpadWorkPointer->color_0a << 3;
    color = scratchpadWorkPointer->color_0a;
    primitive[12] = 1;
    primitive[13] = 1;
    primitive[14] = 1;
    primitive[20] = 1;
    primitive[21] = 1;
    primitive[22] = 1;
    primitive[6] = color * 6;
    appendRenderPrim(2, 28);
  } while (i < 8);
}
