#include "bof3/bof3.h"

/* Shared gate-status halfword and gate byte. The area056/13 gate family at
 * 0x801F30A4-0x801F316C stores 9/10/11/0xD/0xE/0xFFFF through the same pair,
 * where 0xFFFF is the "no gate" value. */
extern volatile u16 D_801490A8;
extern volatile s8 D_801490C7;

/* Second byte of the shared flag bank based at 0x80144EA0; the sibling entry
 * 0x801F2C04 passes 0x80144EA0 itself to setSharedFlagBit as a flag bank. */
extern u8 D_80144EA1; /* @source 0x80144EA1 @kind unknown */

/* Leading three bytes of the shared front-end request record at 0x80145E90:
 * the gate byte, the type byte and a third selector byte. */
extern u8 workRecordGateTable; /* @source 0x80145E91 @kind unknown */
extern u8 workRecordTypeTable; /* @source 0x80145E92 @kind unknown */
extern u8 frontendRequestSelectorState; /* @source 0x80145E93 @kind unknown */

/* Shared scroll pair the world overlays read as row and column. */
extern s16 sharedScrollXState[]; /* @source 0x80145EC6 @kind data */
extern s16 sharedScrollYState;   /* @source 0x80145ECA @kind data */

/* Resident front-end cue routine and the two-argument cue routine. */
void queueFrontendCue(u16 arg0); /* @source 0x8015DF18 */
void activateCellPrimitives(s32 arg0, s32 arg1); /* @source 0x8015507C */

/* @source 0x801F3200
 * @behavior Stores the no-gate sentinel 0xFFFF into the shared gate-status
 *           halfword D_801490A8 and then returns while the shared gate byte
 *           D_801490C7 reads nonzero. When that byte reads zero it queues
 *           front-end cue 0x208 through queueFrontendCue and returns unless the
 *           low seven bits of the shared flag-bank byte D_80144EA1 are all
 *           set, that is unless `(D_80144EA1 & 0x7F) == 0x7F`; the bank's top
 *           bit is not part of the test. Only then does it read the shared
 *           scroll pair and publish a front-end request: gate byte
 *           workRecordGateTable = 2, type byte workRecordTypeTable = 7 and selector byte
 *           frontendRequestSelectorState = 0, followed by activateCellPrimitives over the pair.
 *
 *           The two pair reads precede the three record stores in the
 *           original, so the call arguments reach $a0/$a1 ahead of the store
 *           group and no copy is needed before the call. The 0x18-byte frame
 *           only keeps $ra at 0x10. Takes no arguments and returns nothing;
 *           the value left in $v0 is the last stored constant, which no caller
 *           reads.
 *
 *           The status store precedes the gate load in the original. Both
 *           shared cells use volatile accesses to preserve that ordering.
 * @status partial
 * @match 96.97
 * @residual Gate-load signedness at +0x10: the original uses lb, while this
 *           source emits lbu for the zero test. All other instructions and
 *           the 132-byte function size match under the owning profile.
 */
void stateStatusScrollFlag(
    void) {
  s32 cueArg;
  s32 cueId;

  D_801490A8 = 0xFFFF;
  if (D_801490C7 != 0) {
    return;
  }
  queueFrontendCue(0x208);
  if ((D_80144EA1 & 0x7F) != 0x7F) {
    return;
  }
  cueArg = sharedScrollXState[0];
  cueId = sharedScrollYState;
  workRecordGateTable = 2;
  workRecordTypeTable = 7;
  frontendRequestSelectorState = 0;
  activateCellPrimitives(cueArg, cueId);
}
