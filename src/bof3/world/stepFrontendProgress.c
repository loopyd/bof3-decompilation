#include "bof3/bof3.h"

extern s8 fairyProgress; /* @source 0x801448EC @kind data */
extern u8 uiMode; /* @source 0x801448EB @kind data */
extern u16 D_80146258; /* @source 0x80146258 @kind data */
extern u8 g_ScenarioProgress; /* @source 0x80146864 @kind data */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */
extern u16 D_80145AA4; /* @source 0x80145AA4 @kind data */
extern u16 D_80143F00; /* @source 0x80143F00 @kind data */
extern u8 frontSideRouteState; /* @source 0x80143F03 @kind data */
extern u8 D_801F4984[]; /* @source 0x801F4984 @kind data */

/* @source 0x8015C058 @kind function */
extern void releaseFrontendOverlay(void);
/* @source 0x8015B5D4 @kind function */
extern s32 testSharedFlagBit(void* bank, u8 bit_index);
/* @source 0x801BE1B0 @kind function */
extern void func_801BE1B0(u32 step);
/* @source 0x801F37D4 @kind function */
extern void renderPulsingQuadsBlock(void);

/* @source 0x801F3254
 * @behavior Overlay progress step handler: switches on the signed shared
 *           state-entry progress byte 0x801448EC. Progress 0 releases the
 *           shared front end through releaseFrontendOverlay, tests flag 0x27 of the
 *           main-RAM bank at 0x801448EC + 0x63C through testSharedFlagBit and,
 *           when that flag is clear, runs func_801BE1B0(4), raises bit 0x1000
 *           of D_80146258 and stores progress 1; when the flag is set it
 *           stores progress 0xA. Progress 1 clears g_ScenarioProgress, raises
 *           bits 0 and 1 of D_80146258 and stores progress 2 while
 *           g_ScenarioProgress reads 0x63. Progress 2, while D_80143BB0 reads
 *           zero, saves the original halfword D_80145AA4 at scratchpad
 *           0x1F800000, masks D_80145AA4 to its low 12 bits and then raises
 *           its top nibble from the byte table D_801F4984 indexed by the
 *           original high nibble; it calls renderPulsingQuadsBlock on every
 *           path. Every other progress value does nothing. The common tail
 *           returns without clearing only when D_80143F00 reads 0x28,
 *           progress is not 0xA and frontSideRouteState reads 6; otherwise it clears
 *           uiMode and 0x801448EC and masks D_80146258 with 0xEFF9. Takes
 *           no arguments and returns nothing, keeping a 0x18-byte frame
 *           around ra and s0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepFrontendProgress(void) {
  s8* progress;
  u8* scenario;
  u16 value2;
  u16* cell;

  progress = &fairyProgress;
  switch (*progress) {
    case 0:
      releaseFrontendOverlay();
      if (testSharedFlagBit(progress + 0x63C, 0x27) == 0) {
        func_801BE1B0(4);
        D_80146258 |= 0x1000;
        *progress = 1;
      } else {
        *progress = 0xA;
      }
      break;
    case 1:
      scenario = &g_ScenarioProgress;
      if (*scenario == 0x63) {
        *scenario = 0;
        D_80146258 |= 6;
        *progress = 2;
      }
      break;
    case 2:
      if (D_80143BB0 == 0) {
        cell = &D_80145AA4;
        value2 = *cell;
        PSX_REF(u16, 0x1F800000u) = value2;
        *cell = value2 & 0xFFF;
        *cell |= D_801F4984[value2 >> 12] << 12;
      }
      renderPulsingQuadsBlock();
      break;
    default:
      break;
  }
  if (D_80143F00 == 0x28 && fairyProgress != 0xA && frontSideRouteState == 6) {
    return;
  }
  uiMode = 0;
  fairyProgress = 0;
  D_80146258 &= 0xEFF9;
}
