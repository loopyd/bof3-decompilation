#include "bof3/bof3.h"

/* Shared flag-bank services and work selector of the main executable: the
 * scenario and front-end lifts document 0x8015B580 as the flag-bit setter and
 * 0x8015B5A8 as its bit-clear companion, both keyed on the shared flag-bank
 * word 0x8014686C; 0x8014D8D4 selects the shared work sequence named by its
 * argument. */
void setSharedFlagBit(u32 bank, s32 flag); /* @source 0x8015B580 */
void clearSharedFlagBit(u32 bank, s32 flag); /* @source 0x8015B5A8 */
u32 func_8014D8D4(u8 sequence);         /* @source 0x8014D8D4 */

/* Shared main-executable distance helper: it returns the distance measure of
 * the two coordinate words it is handed, and the callers of the plchar distance
 * family scale that answer by 0x100 per unit. Both call sites here store the
 * answer as the halfword distance field +0x3E of an enemy work record. */
s32 sampleMapHeight(s32 x, s32 y); /* @source 0x8015477C */

/* Map block stamper of this overlay, the lift at 0x800C29AC: the first
 * argument selects the two-byte block origin record and the second the dword
 * fill value. */
void stateMapBlockStamp(u32 origin, u32 fill);

/* Shared flag-bank word the two flag services act on. */
extern u32 D_8014686C; /* @source 0x8014686C @kind data */

/* Presence halfwords of the enemy work records at 0x801EB748 and 0x801EB860,
 * 0x82 bytes into each record: the 0x4000 bit tells whether this mode starter
 * skips the record and the 0x2000 bit selects the flag service for it. */
extern u8 D_801EB7CA[]; /* @source 0x801EB7CA @kind unknown */
extern u8 D_801EB8E2[]; /* @source 0x801EB8E2 @kind unknown */

/* The scratchpad pointer cell holding the work record this handler publishes
 * for each armed record. */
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

/* Shared mode-flag word and signed timer whose word this starter copies into
 * the enemy work segment word 0x801EBF5C while bit 0x2 of the flag word is
 * set. */
extern u32 battlerFlagRecords; /* @source 0x80145FB8 @kind unknown */
extern s32 sharedPositionDepthState; /* @source 0x80145ECC @kind unknown */
extern s32 D_801EBF5C; /* @source 0x801EBF5C @kind unknown */

/* @source 0x800C2AA4
 * @behavior Overlay mode starter of this payload: the three mode dispatchers
 *           raiseModeFlags (0x800C214C), raiseModeFlags2 (0x800C2430) and
 *           raiseModeFlags3 (0x800C2714) are its only callers, reaching it in
 *           mode 0 once the shared battle flag byte is non-zero and in mode 5
 *           unconditionally. It loads the presence halfword 0x801EB7CA of the
 *           enemy work record at 0x801EB748 and, while that halfword's 0x4000
 *           bit is clear, selects by its 0x2000 bit: when that bit is set it
 *           sets flag 0x34 of the shared flag-bank word 0x8014686C through
 *           setSharedFlagBit and requests work sequence 3 through func_8014D8D4,
 *           otherwise it clears that flag through clearSharedFlagBit and requests
 *           work sequence 2. Both arms publish the record base 0x801EB748 into
 *           the scratchpad pointer cell 0x1F800044 and stamp the resident map
 *           block through stateMapBlockStamp(1, 1) or (1, 0). The same two arms
 *           then repeat for the presence halfword 0x801EB8E2 of the record at
 *           0x801EB860, with flag 0x33, work sequences 3 or 2, the record base
 *           0x801EB860, and stateMapBlockStamp(0, 1) or (0, 0). It then measures
 *           both records through sampleMapHeight, publishing the answers in the
 *           halfword 0x801EB66E and 0x80145ECE, and copies the signed word
 *           0x80145ECC into 0x801EBF5C while bit 0x2 of 0x80145FB8 is set. The
 *           0x18-byte frame keeps $ra at 0x14 and the one saved register $s0
 *           at 0x10 across the calls; takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void startOverlayMode(void) {
  u8* band;
  u16 flags;

  band = D_801EB7CA;
  flags = *(u16*)band;
  if ((flags & 0x4000) == 0) {
    if ((flags & 0x2000) != 0) {
      setSharedFlagBit(D_8014686C, 0x34);
      D_1F800044 = band - 0x82;
      func_8014D8D4(3);
      stateMapBlockStamp(1, 1);
    } else {
      clearSharedFlagBit(D_8014686C, 0x34);
      D_1F800044 = band - 0x82;
      func_8014D8D4(2);
      stateMapBlockStamp(1, 0);
    }
  }
  band = D_801EB8E2;
  flags = *(u16*)band;
  if ((flags & 0x4000) == 0) {
    if ((flags & 0x2000) != 0) {
      setSharedFlagBit(D_8014686C, 0x33);
      D_1F800044 = band - 0x82;
      func_8014D8D4(3);
      stateMapBlockStamp(0, 1);
    } else {
      clearSharedFlagBit(D_8014686C, 0x33);
      D_1F800044 = band - 0x82;
      func_8014D8D4(2);
      stateMapBlockStamp(0, 0);
    }
  }
  D_801EB66E = sampleMapHeight(enemyActionRecordTable, D_801EB668);
  sharedPositionDistanceState = sampleMapHeight(sharedPositionXState, sharedPositionYState);
  if ((battlerFlagRecords & 0x2) != 0) {
    D_801EBF5C = sharedPositionDepthState;
  }
}
