#include "bof3/world/area03213_internal.h"

/* @source 0x801F2D18
 * @behavior Emits the scratch record quad ring through the local primitive
 * helper, then advances the scratch record work byte at offset 9 by 0x0f and,
 * once that byte reaches 0x3d, parks it at 0xff and advances the state byte at
 * offset 1.
 * @status exact
 * @match 100.00
 * @residual none
 * Live audit: 37/37 instructions, 148 -> 148 bytes, exact on the first shape;
 * the sibling renderFanRadiusExpires supplied the call/prologue idiom. State 1 of the
 * local handler table at 0x801F3F6C; its relocation-different twin is
 * drawAndGrowWorkByte9ThenAdvanceScenarioScena0300_801F8710 in
 * emi/scenario/scena03/00.
 */
void renderGrowWorkAdvance(void) {
  renderGouraudFanTriangles(*(s16*)(scratchpadWorkPointer + 0x2e), *(s16*)(scratchpadWorkPointer + 0x30),
                scratchpadWorkPointer[9], 0x80, 0);
  scratchpadWorkPointer[9] += 0xf;
  if (scratchpadWorkPointer[9] >= 0x3d) {
    scratchpadWorkPointer[9] = 0xff;
    scratchpadWorkPointer[1]++;
  }
}
