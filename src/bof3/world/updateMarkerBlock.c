#include "bof3/bof3.h"

extern u8* publishedWorkRecordState; /* @source 0x80146250 @kind unknown */
extern u8 exeFlagBank[]; /* @source 0x80144F28 @kind data */
extern u8 frontSideRouteState; /* @source 0x80143F03 @kind data */
extern s8 uiMode; /* @source 0x801448EB @kind data */

/* @source 0x8015B5D4 @kind function */
extern s32 testSharedFlagBit(void* bank, u8 bit_index);
/* @source 0x801F30B8 @kind function */
extern s32 readCellNodeFlag(s32 pos0, s32 pos1);
/* @source 0x8015507C @kind function */
extern void activateCellPrimitives(s16 x, s16 y);
/* @source 0x80155218 @kind function */
extern void func_80155218(s32 x, s32 y);
/* @source 0x8015DF18 @kind function */
extern void queueFrontendCue(u32 cue);
/* @source 0x801F369C @kind function */
extern void queueUiBlockFill(void);
/* @source 0x801F372C @kind function */
extern void queueShiftedInsideBlock(s32 pos0, s32 pos1);
/* @source 0x801F3570 @kind function */
extern s32 matchGridCue(void);

/* @source 0x801F3400
 * @behavior Overlay marker-block update handler. It returns zero unless
 *           frontSideRouteState reads 6, work byte 0x2B of the pointer at 0x80146250
 *           reads zero, flag 0x27 of the main-RAM bank at 0x80144F28 reads
 *           clear through testSharedFlagBit and uiMode reads 0x10. It then
 *           queues the sixteen shared marker-block elements through
 *           queueUiBlockFill, extracts the signed cell coordinates from the
 *           packed high halves of its two arguments and, when they lie in the
 *           0x94..0x97 by 0x20..0x23 block, queries the cell node flag through
 *           0x801F30B8: a zero low byte requests the pair through activateCellPrimitives
 *           and a nonzero one through func_80155218. That path then queues the
 *           shifted block element through queueShiftedInsideBlock and cues
 *           0x205 through queueFrontendCue before returning zero. When the pair is
 *           outside the block, a zero low byte from matchGridCue makes the
 *           handler request every cell of the four-by-four block through
 *           func_80155218 before returning zero. Takes two packed s32
 *           arguments, returns zero, and keeps a 0x28-byte frame around ra
 *           and the saved state registers.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 updateMarkerBlock(s32 pos0, s32 pos1) {
  s16 x;
  s16 y;
  s32 packedX;
  u8 i;
  u8 j;

  if (frontSideRouteState != 6) {
    return 0;
  }
  if (publishedWorkRecordState[0x2B] != 0) {
    return 0;
  }
  if (testSharedFlagBit(exeFlagBank, 0x27) != 0) {
    return 0;
  }
  if (uiMode != 0x10) {
    return 0;
  }
  queueUiBlockFill();
  if ((u32)((pos0 >> 16) - 0x94) < 4) {
    if ((u32)((pos1 >> 16) - 0x20) < 4) {
      x = pos0 >> 16;
      y = pos1 >> 16;
      if ((readCellNodeFlag(x, y) & 0xFF) == 0) {
        activateCellPrimitives(x, y);
      } else {
        func_80155218(x, y);
      }
      queueShiftedInsideBlock(pos0, pos1);
      queueFrontendCue(0x205);
      return 0;
    }
  }
  if ((matchGridCue() & 0xFF) == 0) {
    for (i = 0; i < 4; i++) {
      for (j = 0; j < 4; j++) {
        packedX = ((u8)i + 0x94) << 16;
        func_80155218(packedX >> 16, (u8)j + 0x20);
      }
    }
  }
  return 0;
}
