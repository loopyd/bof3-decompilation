#include "bof3/bof3.h"

/* Shared world id halfword of the main-executable data segment: this body reads
 * it twice, once for the 0x94 gate and once for the 0xBF gate.
 * @source 0x80143F00 @kind unknown
 */
extern u16 D_80143F00;
/* Front-side byte of the same segment, read once under the 0x94 world gate.
 * @source 0x80143F03 @kind unknown
 */
extern u8 frontSideRouteState;
/* Shared scenario flag word, handed to the main-executable flag tester
 * testSharedFlagBit with ids 0x10 and 5.
 * @source 0x8014686C @kind data
 */
extern u32 D_8014686C;
/* Shared primary state byte of the front-end state tuple, stored with one `sb`
 * on each success arm.
 * @source 0x80146874 @kind data
 */
extern u8 D_80146874;
/* Shared secondary sub-state byte of the same tuple, stored with one `sb` on
 * each success arm.
 * @source 0x80146875 @kind data
 */
extern u8 D_80146875;

s32 testSharedFlagBit(u32 flags, s32 id);
void startFrontendSession(void); /* @source 0x8015C088 */
extern u8 readMapCellCode(s16 col, s16 row); /* @source 0x80166CB0 */

/* @source 0x801FB648
 * @behavior Overlay front-end gate that chooses between two primary-state
 * requests. The first arm needs the shared world id halfword D_80143F00 to read
 * 0x94, the front-side byte frontSideRouteState to read 4, testSharedFlagBit to report flag
 * 0x10 clear in the shared flag word D_8014686C, the first argument to equal the
 * packed 16.16 position word 0x738000 and the arithmetic high half of the second
 * argument to lie in 0x36..0x37; it then runs the shared front-end startup helper
 * startFrontendSession, requests primary scene state 4 with secondary sub-state 0 by
 * storing 4 in the shared primary state byte D_80146874 and 0 in the shared
 * secondary sub-state byte D_80146875, and returns 1. Failing any test it falls
 * through to the second arm, which re-reads D_80143F00, needs it to read 0xBF and
 * needs testSharedFlagBit to report flag 5 set; it then probes the map code under the
 * projected position through readMapCellCode, counting the answer 0xA6 at that cell
 * and, only while the matching low 16 bits of the argument are nonzero, at the
 * cell one further along the first coordinate, at the cell one further along the
 * second coordinate and at the cell one further along both, and on a nonzero count
 * runs startFrontendSession and requests primary state 2 with secondary sub-state 0x14
 * before returning 1. Every other path returns 0.
 *
 * Representation notes. Assigning the comparison directly to centre and
 * reusing col and row throughout matches 90/129 instructions. Incrementing
 * centre conditionally grows the frame to 0x38 bytes (83/129). Recomputing
 * the high halves at the last two calls restores the 0x30-byte frame and
 * shift instructions, with 0xA6 held in $s6 across the second call.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 requestWorldCodeNeighbour(
    s32 colPosition, s32 rowPosition) {
  s32 col;
  s32 row;
  u8 code;
  u8 centre;
  u8 hits;

  if (D_80143F00 == 0x94 && frontSideRouteState == 4 &&
      testSharedFlagBit(D_8014686C, 0x10) == 0 && colPosition == 0x738000 &&
      (u32)((rowPosition >> 16) - 0x36) < 2u) {
    startFrontendSession();
    D_80146874 = 4;
    D_80146875 = 0;
    return 1;
  }
  if (D_80143F00 != 0xBF) {
    return 0;
  }
  if (testSharedFlagBit(D_8014686C, 5) == 0) {
    return 0;
  }
  col = colPosition >> 16;
  row = rowPosition >> 16;
  code = readMapCellCode(col, row);
  centre = 0;
  if (code == 0xA6) {
    centre++;
  }
  hits = centre;
  if ((colPosition & 0xFFFF) != 0) {
    code = readMapCellCode(col + 1, row);
    if (code == 0xA6) {
      hits = centre + 1;
    }
  }
  if ((rowPosition & 0xFFFF) != 0) {
    code = readMapCellCode(colPosition >> 16, (rowPosition >> 16) + 1);
    if (code == 0xA6) {
      hits += 1;
    }
  }
  if ((colPosition & 0xFFFF) != 0 && (rowPosition & 0xFFFF) != 0) {
    code = readMapCellCode((colPosition >> 16) + 1, (rowPosition >> 16) + 1);
    if (code == 0xA6) {
      hits += 1;
    }
  }
  if (hits == 0) {
    return 0;
  }
  startFrontendSession();
  D_80146874 = 2;
  D_80146875 = 0x14;
  return 1;
}
