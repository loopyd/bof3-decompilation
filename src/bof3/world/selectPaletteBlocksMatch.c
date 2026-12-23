#include "bof3/bof3.h"

/* @source 0x1F800044 @kind unknown */
extern u8* scratchpadWorkPointer;
/* @source 0x801F6278 @kind data */
extern u8 paletteStepRowTable[];
/* @source 0x801F627D @kind data */
extern u8 paletteTickRowTable[];
/* @source 0x80144F28 @kind unknown */
extern s32 exeFlagBank;

void copyPaletteStageBlock(u32 sourceRow, u32 sourceBlock,
                                               u32 destinationRow, u32 destinationBlock);

/* @source 0x801F4D20
 * @behavior Tests the shared word shifted right four against the mask and value
 *           nibbles of work halfword +0x3A. On a match, sets work byte +2 to 3
 *           and selects palette block 9; otherwise increments byte +2 and
 *           selects block 1. Copies that block to block 0 in the row indexed
 *           by signed work halfword +0x36 in table 0x801F6278, then copies
 *           block 8 to block 0 in the row from table 0x801F627D at the reloaded
 *           index. Reloads the work pointer after stores and calls. Takes no
 *           arguments; returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void selectPaletteBlocksMatch(void) {
  u8* work;
  u32 condition;
  u32 mask;
  u32 row;
  s32 flags;

  work = scratchpadWorkPointer;
  flags = exeFlagBank >> 4;
  condition = *(u16*)(work + 0x3A);
  mask = (condition >> 4) & 15;
  if ((flags & mask) == (condition & 15)) {
    work[2] = 3;
    row = paletteStepRowTable[*(s16*)(scratchpadWorkPointer + 0x36)];
    copyPaletteStageBlock(row, 9, row, 0);
  } else {
    work[2]++;
    row = paletteStepRowTable[*(s16*)(scratchpadWorkPointer + 0x36)];
    copyPaletteStageBlock(row, 1, row, 0);
  }
  row = paletteTickRowTable[*(s16*)(scratchpadWorkPointer + 0x36)];
  copyPaletteStageBlock(row, 8, row, 0);
}
