#include "bof3/bof3.h"

extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */
extern u8 tableStepRamp[]; /* @source 0x801F3E90 @kind data */
extern u8 D_801F3EBC[]; /* @source 0x801F3EBC @kind data */
extern u8 D_801F3ED8[]; /* @source 0x801F3ED8 @kind data */

extern void renderRotatedTemplateQuads(s32 arg0, s32 arg1); /* @source 0x801F2F38 */
extern void renderTexturedQuadPrim(s32 arg0, s32 arg1); /* @source 0x801F31DC */
extern void renderSampledTileRing(s32 arg0); /* @source 0x801F33D4 */
extern void setSharedFlagBit(void* arg0, u8 bit_index); /* @source 0x8015B580 */
extern void activateCellPrimitives(s32 arg0, s32 arg1); /* @source 0x8015507C */
extern s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */
extern void stateClearWorkHead(void); /* @source 0x80196070 */

/* @source 0x801F2DDC
 * @behavior Dispatch-table callback at 0x801F3EB8. When work byte +9 is
 *           nonzero, calls 0x801F2F38 with 1 and table 0x801F3E90 indexed by
 *           that byte and scaled by 16, then advances the byte. At 23 it
 *           calls 0x8015B580 on bank 0x80144F28 with 0x50, calls 0x8015507C
 *           with 0x13 and 0x25, and clears byte +9. When 0x8015B5D4 reports
 *           bank index 0x4F set, calls 0x801F31DC from tables 0x801F3EBC
 *           and 0x801F3ED8 for byte +10 below 25, then calls 0x801F33D4
 *           with byte +10. Advances byte +10 unconditionally and calls
 *           0x80196070 at 49 or above. The work pointer is reloaded from
 *           scratchpad cell 0x1F800044 at each original access group.
 *           Takes no arguments and returns nothing; callee roles remain
 *           address-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateTableCallsReset(void) {
  u32 step;
  u32 index;

  step = scratchpadWorkPointer[9];
  if (step != 0) {
    renderRotatedTemplateQuads(1, tableStepRamp[step] << 4);
    scratchpadWorkPointer[9]++;
  }
  if (scratchpadWorkPointer[9] == 23) {
    setSharedFlagBit(&exeFlagBank, 0x50);
    activateCellPrimitives(0x13, 0x25);
    scratchpadWorkPointer[9] = 0;
  }
  if (testSharedFlagBit((u32)&exeFlagBank, 0x4F) != 0) {
    index = scratchpadWorkPointer[10];
    if (index < 25) {
      renderTexturedQuadPrim(D_801F3EBC[index] << 2, D_801F3ED8[index >> 1]);
    }
    renderSampledTileRing(scratchpadWorkPointer[10]);
  }
  scratchpadWorkPointer[10]++;
  if (scratchpadWorkPointer[10] >= 49) {
    stateClearWorkHead();
  }
}
