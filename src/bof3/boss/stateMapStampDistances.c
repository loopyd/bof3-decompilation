#include "bof3/bof3.h"

/* Resource request helper of the shared main executable, the same one-argument
 * helper the exact family sibling setupOwner0PairRecord declares; this handler
 * requests resource 4 before it stamps the map block. */
void selectActiveWorkSequence(u32 resource); /* @source 0x8014D6B8 */

/* Shared main-executable enemy accumulation pass at 0x801E54EC, which the
 * accumulated enemy totals lift of the battle image documents. This handler
 * runs it once per invocation and reads nothing back from it. */
void func_801E54EC(void); /* @source 0x801E54EC */

/* Shared main-executable distance helper: it returns the distance measure of
 * the two coordinate words it is handed, and the callers of the plchar distance
 * family scale that answer by 0x100 per unit. Both call sites here store the
 * answer as the halfword distance field +0x3E of an enemy work record. */
s32 sampleMapHeight(s32 x, s32 y); /* @source 0x8015477C */

/* Map block stamper of this overlay, the exact lift at 0x800C29AC: the first
 * argument selects the two-byte block origin record and the second the dword
 * fill value. */
void stateMapBlockStamp(u32 origin, u32 fill);

/* The scratchpad pointer cell holding the work record this handler reads and
 * resets; every store through a reloaded cursor re-reads the cell. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Position words and distance halfword of the two enemy work records this
 * handler measures: 0x801EB664/0x801EB668 are the +0x34 and +0x38 words of the
 * band at 0x801EB630 with the distance halfword +0x3E at 0x801EB66E, and
 * 0x80145EC4/0x80145EC8 are the same two words of the 0x140-stride local work
 * record at 0x80145E90 with its distance halfword +0x3E at 0x80145ECE. */
extern s32 enemyActionRecordTable; /* @source 0x801EB664 @kind unknown */
extern s32 D_801EB668; /* @source 0x801EB668 @kind unknown */
extern u16 D_801EB66E; /* @source 0x801EB66E @kind unknown */
extern s32 sharedPositionXState; /* @source 0x80145EC4 @kind unknown */
extern s32 sharedPositionYState; /* @source 0x80145EC8 @kind unknown */
extern u16 sharedPositionDistanceState; /* @source 0x80145ECE @kind unknown */

/* @source 0x800C1F28
 * @behavior Overlay handler at 0x800C1F28, word 4 of the six-word handler run
 *           based at 0x800C2D94 whose other words are the shared main-executable
 *           hooks 0x801E3BAC, 0x801E3BD0, 0x801E3BAC, 0x801E4490 and 0x801E4928;
 *           the payload holds no jal naming this span, so that run word is its
 *           only reference. It requests resource 4 through selectActiveWorkSequence, runs
 *           the shared enemy accumulation pass func_801E54EC, and stamps the
 *           resident map block with fill value 2, reading the work record byte
 *           5 published at the scratchpad pointer cell 0x1F800044: the original
 *           keeps one test branch on that byte, block 1 when it reads 4 and
 *           block 0 otherwise, and its two arms share the one call tail that
 *           branch selects. It then measures both work records through
 *           sampleMapHeight, publishing the answer for the
 *           0x801EB630 band into the halfword 0x801EB66E and the answer for the
 *           0x80145E90 run into the halfword 0x80145ECE. Finally it clears bit
 *           0x40 of the work record byte 0, stores 3 into that record's byte 1
 *           and clears bytes 2 and 3. Every store through a reloaded cursor
 *           re-reads the cell, since a store through the loaded pointer may alias
 *           it, so the byte 0 clear and the three stores each carry their own
 *           pointer load. The 0x18-byte frame keeps $ra at 0x10 across the five
 *           calls, the body takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateMapStampDistances(void) {
  u8* work;

  selectActiveWorkSequence(4);
  func_801E54EC();
  if (D_1F800044[5] == 4) {
    stateMapBlockStamp(1, 2);
  } else {
    stateMapBlockStamp(0, 2);
  }
  D_801EB66E = sampleMapHeight(enemyActionRecordTable, D_801EB668);
  sharedPositionDistanceState = sampleMapHeight(sharedPositionXState, sharedPositionYState);
  work = D_1F800044;
  work[0] &= 0xBF;
  D_1F800044[1] = 3;
  D_1F800044[2] = 0;
  D_1F800044[3] = 0;
}
