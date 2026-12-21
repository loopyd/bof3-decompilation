#include "bof3/bof3.h"

/* @source 0x80144F28 @kind unknown */
extern s32 exeFlagBank;

s32 testSharedFlagBit(u32 arg0, s32 arg1); /* @source 0x8015B5D4 */

/* @source 0x801F56C4
 * @behavior Tests flag 7 of the main-RAM flag bank 0x80144F28 through the
 *           shared flag tester testSharedFlagBit; when it reports the flag set,
 *           loads the work record pointer from the scratchpad cell 0x1F800044
 *           and increments work byte +2, the dispatch step byte. Shares the
 *           guard-and-advance shape of the neighbouring panel handlers.
 *           Takes no arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void incrementStepSharedSet(void) {
  u8* work;

  if (testSharedFlagBit((u32)&exeFlagBank, 7) != 0) {
    work = SPAD_PTR_SLOT(u8, 0x44);
    work[2]++;
  }
}
