#include "bof3/bof3.h"

/* Front-side byte of the shared main executable: this body requires it to read
 * 2 before probing.
 * @source 0x80143F03 @kind data
 */
extern u8 frontSideRouteState;
/* @source 0x80144F28 @kind data */
extern u8 exeFlagBank; /* @source 0x80144F28 */
/* Front-end state entry and progress byte of the shared main executable.
 * @source 0x801448EB @kind data
 */
extern u8 uiMode; /* @source 0x801448EB */
/* @source 0x801448EC @kind data */
extern u8 fairyProgress; /* @source 0x801448EC */
/* Scratchpad byte counting matching neighbour probes.
 * @source 0x1F800000 @kind data
 */
extern u8 scratchpadTypeFlagsTable[]; /* @source 0x1F800000 */

/* Shared flag tester of the main executable. */
extern s32 testSharedFlagBit(u32 bank, s32 flag); /* @source 0x8015B5D4 */
/* Shared front-end startup helper of the main executable. */
void startFrontendSession(void); /* @source 0x8015C088 */
/* Map code probe of the shared main executable. */
extern s32 readMapCellCode(s16 arg0, s16 arg1); /* @source 0x80166CB0 */

/* @source 0x801F3CF0
 * @behavior Overlay handler that runs only when the shared front-side byte
 *           0x80143F03 reads 2 and the flag tester testSharedFlagBit reports flag
 *           0x73 of bank 0x80144F28 clear. It clears scratchpad byte
 *           0x1F800000 and probes the map cell at the supplied packed signed
 *           coordinate pair and, when their low halves are nonzero, the cells
 *           one column further, one row further and both one column and one
 *           row further through readMapCellCode, incrementing that scratch byte
 *           for every probe whose low byte is 0x89. When the scratch count is
 *           nonzero it runs startFrontendSession and writes 0x30 to 0x801448EB and
 *           0x14 to 0x801448EC. Every path returns 0.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 testNeighborTileCode(s32 x, s32 y) {
  if (frontSideRouteState != 2) {
    return 0;
  }
  if (testSharedFlagBit((u32)&exeFlagBank, 0x73) != 0) {
    return 0;
  }
  scratchpadTypeFlagsTable[0] = 0;
  if ((readMapCellCode(x >> 16, y >> 16) & 0xFF) == 0x89) {
    scratchpadTypeFlagsTable[0] = scratchpadTypeFlagsTable[0] + 1;
  }
  if ((x & 0xFFFF) != 0) {
    if ((readMapCellCode((x >> 16) + 1, y >> 16) & 0xFF) == 0x89) {
      scratchpadTypeFlagsTable[0] = scratchpadTypeFlagsTable[0] + 1;
    }
  }
  if ((y & 0xFFFF) != 0) {
    if ((readMapCellCode(x >> 16, (y >> 16) + 1) & 0xFF) == 0x89) {
      scratchpadTypeFlagsTable[0] = scratchpadTypeFlagsTable[0] + 1;
    }
  }
  if (((x & 0xFFFF) != 0) && ((y & 0xFFFF) != 0)) {
    if ((readMapCellCode((x >> 16) + 1, (y >> 16) + 1) & 0xFF) == 0x89) {
      scratchpadTypeFlagsTable[0] = scratchpadTypeFlagsTable[0] + 1;
    }
  }
  if ((scratchpadTypeFlagsTable[0] & 0xFF) != 0) {
    startFrontendSession();
    uiMode = 0x30;
    fairyProgress = 0x14;
  }
  return 0;
}
