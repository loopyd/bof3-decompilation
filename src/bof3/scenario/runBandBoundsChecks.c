#include "bof3/bof3.h"

extern u16 D_80143F00;
extern u32 D_8014686C;

/* Shared scenario flag-word tester at 0x8015B5D4. */
s32 testSharedFlagBit(u32 arg0, s32 arg1);

/* Target-local stage helpers in this overlay. */
void requestIndexedOffsetBounds(u8 index);
void requestPrimaryIndexedBounds(u8 index);
void checkUpperBand18000(u8 index);
void checkLowerBand18000(u8 index);
void checkForwardBand20000(u8 index);
void checkBackwardBand10000(u8 index);
void checkSkewedBand40000(u8 index);
void checkSkewedBand30000(u8 index);
void checkBackwardBand18000(u8 index);
void checkForwardBand10000(u8 index);
void checkForwardBand50000(u8 index);
void checkForwardBand40000(u8 index);
void runStartupCellMatch(void);
void queuePrimaryCellMatch(void);

/* @source 0x801F7A9C
 * @behavior Chain slot 3 of the 31-word code-pointer run at 0x801FE288 that
 * callProgressChainHandler indexes with the signed chain byte D_80146872.
 * When the shared flag-word tester testSharedFlagBit reports bit 0x3F clear on
 * D_8014686C and the shared event halfword D_80143F00 reads 0x1A, it runs the
 * overlay's ordered bounds gates: bit 0x28 schedules
 * requestIndexedOffsetBounds(0), bit 0x29 schedules requestPrimaryIndexedBounds(0),
 * and when bit 7 is clear or bit 0x34 is set it gates bit 0x2B on
 * checkUpperBand18000(5) and bit 0x2C on checkLowerBand18000(5). It always runs
 * checkForwardBand20000(1), checkBackwardBand10000(2), checkSkewedBand40000(3)
 * and checkSkewedBand30000(4), then under the same bit-7/0x34 condition runs
 * checkBackwardBand18000(6), checkForwardBand10000(7) and checkForwardBand50000(8).
 * Finally, when bit 0x2E is clear it runs checkForwardBand40000(9) and
 * runStartupCellMatch(), otherwise queuePrimaryCellMatch(). It takes no
 * arguments, returns nothing, and its 0x18-byte frame keeps only $ra. The span
 * opens on its own frame and closes on one jr $ra; it holds no absolute case
 * table and no byte-identical copy exists in the payload set, so the data,
 * carve and clone levers are ineligible and the body was written directly from
 * the original instructions.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runBandBoundsChecks(void) {
  if (testSharedFlagBit(D_8014686C, 0x3F) == 0 && D_80143F00 == 0x1A) {
    if (testSharedFlagBit(D_8014686C, 0x28) != 0) {
      requestIndexedOffsetBounds(0);
    }
    if (testSharedFlagBit(D_8014686C, 0x29) != 0) {
      requestPrimaryIndexedBounds(0);
    }
    if (testSharedFlagBit(D_8014686C, 7) == 0 ||
        testSharedFlagBit(D_8014686C, 0x34) != 0) {
      if (testSharedFlagBit(D_8014686C, 0x2B) != 0) {
        checkUpperBand18000(5);
      }
      if (testSharedFlagBit(D_8014686C, 0x2C) != 0) {
        checkLowerBand18000(5);
      }
    }
    checkForwardBand20000(1);
    checkBackwardBand10000(2);
    checkSkewedBand40000(3);
    checkSkewedBand30000(4);
    if (testSharedFlagBit(D_8014686C, 7) == 0 ||
        testSharedFlagBit(D_8014686C, 0x34) != 0) {
      checkBackwardBand18000(6);
      checkForwardBand10000(7);
      checkForwardBand50000(8);
    }
    if (testSharedFlagBit(D_8014686C, 0x2E) == 0) {
      checkForwardBand40000(9);
      runStartupCellMatch();
    } else {
      queuePrimaryCellMatch();
    }
  }
}
