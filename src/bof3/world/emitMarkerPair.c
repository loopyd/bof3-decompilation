#include "bof3/world/area02713_internal.h"
void linkGridPrimitive(s32 arg0, s32 arg1, s32 arg2, s32 arg3); /* @source 0x80155A08 */

/* @behavior advances the local scratch state when the loader poll succeeds, then
 * emits the two fixed world markers through `emitMarkerQuad`.
 * @source 0x801F31CC
 * @status exact
 * @match 100.00
 * @residual none
 */
void emitMarkerPair(void) {
  s16 point[3];

  if (testSharedFlagBit((u32)recordCallbackState, 0x17) != 0) {
    WORLD00_AREA027_SCRATCH_PTR[2] += 1u;
    *(u32*)(WORLD00_AREA027_SCRATCH_PTR + 0x0c) = 0u;
  }

  point[0] = (s16)0xe340u;
  point[1] = (s16)0xe3c0u;
  point[2] = 0;
  emitMarkerQuad(point, 0, 0x13500126u);
  linkGridPrimitive(0x468000, 0x478000, 0, 0x28);

  point[0] = (s16)0xe340u;
  point[1] = (s16)0xe4c0u;
  point[2] = 0;
  emitMarkerQuad(point, 0x800, 0x13510125u);
  linkGridPrimitive(0x468000, 0x498000, -1, 0x28);
}
