#include "bof3/bof3.h"

/* Shared main-RAM flag bank this callback tests and toggles through the flag
 * helpers below. */
extern u8 exeFlagBank; /* @source 0x80144F28 @kind data */

/* Leading byte of the main-RAM game-mode record table: the callback accepts a
 * record only when this byte differs from the fixed value 3. */
extern u8 recordGameModeTable; /* @source 0x80145E98 @kind data */

/* Shared main-RAM state bytes the hit path publishes. */
extern u8 uiMode; /* @source 0x801448EB @kind data */
extern u8 fairyProgress; /* @source 0x801448EC @kind data */
extern u8 fairySlotIndexState; /* @source 0x801448ED @kind data */

/* Trigger table of this payload at 0x801F4908: four 4-byte records whose first
 * two bytes are the argument pair, whose third byte is the eight-bit flag mask
 * and whose fourth byte is the bank bit that gates and closes the callback.
 * Addressed as four byte symbols one apart so every field keeps its own base,
 * with a byte offset of four times the record index. */
extern u8 D_801F4908[]; /* @source 0x801F4908 @kind data */
extern u8 D_801F4909[]; /* @source 0x801F4909 @kind data */
extern u8 D_801F490A[]; /* @source 0x801F490A @kind data */
extern u8 D_801F490B[]; /* @source 0x801F490B @kind data */

/* Four bank bits the mask bytes of the trigger table name: mask bit below four
 * clears the matching entry, mask bit from four sets it. */
extern u8 D_801F4928[]; /* @source 0x801F4928 @kind data */

/* Local box-hit probe of this target: answers nonzero when the shared work
 * records project into one of the box rows its own table holds. */
extern s32 checkHitsAnyBox(void); /* @source 0x801F3CF0 @kind function */

/* Shared flag and interface services of the main executable. */
extern s32 testSharedFlagBit(u32 flag_base, s32 bit_index); /* @source 0x8015B5D4 */
extern void startFrontendSession(void); /* @source 0x8015C088 */
extern void clearSharedFlagBit(void *flag_bank, u8 bit_index); /* @source 0x8015B5A8 */
extern void setSharedFlagBit(void *flag_bank, u8 bit_index); /* @source 0x8015B580 */
extern void queueFrontendCue(u16 cue); /* @source 0x8015DF18 */
extern void func_8019ABB0(s32 arg0); /* @source 0x8019ABB0 */

/* @source 0x801F3A14
 * @behavior Overlay callback taking two word arguments, which it masks to
 *           bytes before it scans the four 4-byte records of this payload's
 *           trigger table at 0x801F4908 for the first record whose first two
 *           bytes equal the two arguments and whose scan also finds the shared
 *           main-RAM game-mode byte 0x80145E98 not equal to 3. A search that
 *           finds no record returns 0.
 *           For the matched record it returns 0 when the shared flag tester
 *           0x8015B5D4 reports bit 0x1C of the shared flag bank 0x80144F28 set
 *           or reports the record's fourth-byte bank bit set. It then calls the
 *           target's box-hit probe checkHitsAnyBox: an answer that is nonzero
 *           after the byte cast calls 0x8015C088, writes 0x0A, 0x0A and 0x15
 *           into the shared state bytes 0x801448EB, 0x801448EC and 0x801448ED
 *           and returns 0. A zero answer walks the eight bits of the matched
 *           record's third byte: each set bit below four clears the bank bit
 *           the matching entry of the four-byte table 0x801F4928 names through
 *           the shared clear service 0x8015B5A8, and each set bit from four
 *           sets it through the shared set service 0x8015B580. The callback
 *           then sets the record's fourth-byte bank bit through setSharedFlagBit,
 *           queues sound cue 0x200 through queueFrontendCue, calls func_8019ABB0
 *           with 0xF and returns 1.
 *
 *           Boundary and levers: no jal and no word of this payload names
 *           0x801F3A14, so its caller and both argument roles stay structural.
 *           The payload span 0x801F3A14-0x801F3BE3 is one complete function of
 *           0x1D0 bytes with its own 0x20-byte frame and one jr $ra epilogue,
 *           so data and carve are ineligible; no other target holds a twin of
 *           this body, so the clone lever is declined and the shape comes from
 *           the exact trigger callbacks stateMatchedTriggerFlag and
 *           claimEmptyRecordBox.
 *           Measured shapes: the mask table access at 0x801F490A is indexed by
 *           `i << 2` rather than `i * 4`, because the multiply spelling lets the
 *           compiler hoist the symbol base into a pointer register and adds one
 *           instruction at the mask read; the wanted game-mode literal lives in
 *           a local assigned before the record offset clear so its constant load
 *           precedes the offset clear in the prologue, and the gate then matched
 *           all 116 instructions at the original 464 bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 stateMatchedTriggerBox(s32 arg0, s32 arg1) {
  s32 i;
  s32 off;
  s32 j;
  u8* mode;
  s32 wanted;

  i = 0;
  arg0 &= 0xFF;
  arg1 &= 0xFF;
  mode = &recordGameModeTable;
  wanted = 3;
  off = 0;
  for (; i < 4; i++, off += 4) {
    if (arg0 == D_801F4908[off] && arg1 == D_801F4909[off] &&
        *mode != wanted) {
      break;
    }
  }
  if (i == 4) {
    return 0;
  }
  if (testSharedFlagBit((u32)&exeFlagBank, 0x1C) != 0) {
    return 0;
  }
  if (testSharedFlagBit((u32)&exeFlagBank, D_801F490B[i * 4]) != 0) {
    return 0;
  }
  if ((checkHitsAnyBox() & 0xFF) != 0) {
    startFrontendSession();
    uiMode = 0x0A;
    fairyProgress = 0x0A;
    fairySlotIndexState = 0x15;
    return 0;
  }
  for (j = 0; j < 8; j++) {
    if (((D_801F490A[i << 2] >> j) & 1) != 0) {
      if (j < 4) {
        clearSharedFlagBit(&exeFlagBank, D_801F4928[j & 3]);
      } else {
        setSharedFlagBit(&exeFlagBank, D_801F4928[j & 3]);
      }
    }
  }
  setSharedFlagBit(&exeFlagBank, D_801F490B[i * 4]);
  queueFrontendCue(0x200);
  func_8019ABB0(0xF);
  return 1;
}
