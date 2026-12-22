#include "bof3/bof3.h"

/* Front-side byte of the shared 0x80143F00 game-mode tuple. The sibling world
 * handlers of this family gate on it, and this body reads it with `lbu` before
 * the frame is created and again after every call.
 * @source 0x80143F03 @kind data
 */
extern u8 frontSideRouteState;

/* Shared main-RAM flag bank of the main executable, used only as the base
 * argument of the shared flag tester. Splat binds the address through this
 * target's generated undefined-syms map, so no target-map row is needed.
 * @source 0x80144F28 @kind data
 */
extern u8 exeFlagBank;

/* Five-byte marker-run records of this payload: eight of them at 0x801F4D94
 * and one more at 0x801F4DBC. The body addresses each run by its own fixed
 * base and the record queue queueMarkerRun at 0x801F4300 consumes the rows.
 * @source 0x801F4D94 @kind data
 */
extern u8 D_801F4D94[];
/* @source 0x801F4DBC @kind data */
extern u8 D_801F4DBC[];

/* Shared flag tester of the main executable, outside this payload: this
 * target's generated undefined_funcs_auto.txt binds the address, so the raw
 * name stays and no map row is owed. */
/* @source 0x8015B5D4 */
s32 testSharedFlagBit(u32 arg0, s32 arg1);

/* In-payload run emitter of this target at 0x801F4300. */
void queueMarkerRun(u8* record, u8 mode);

/* @source 0x801F3B04
 * @behavior Overlay handler that enables or disables this overlay marker runs
 *           from the shared front-side byte frontSideRouteState. While that byte reads
 *           zero it queues the first two runs, at record base 0x801F4D94 and
 *           its next record 0x05 bytes later, with mode 1. When the byte reads
 *           1 it tests flag 0x7A of the main-RAM flag bank 0x80144F28 through
 *           the shared flag tester testSharedFlagBit and walks records 2 and 3 with
 *           mode 1 when that flag is clear or mode 0 when it is set, then does
 *           the same for records 4 and 5 against flag 0x7B and for records 6
 *           and 7 against flag 0x7C, re-reading the flag byte each time through
 *           the tester. When the byte reads 2 it queues the record at
 *           0x801F4DBC with mode 1. Each loop starts its byte index at the
 *           record pair first index, calls the run emitter for the record at
 *           base plus index times 0x05 and stops when the byte index reaches
 *           the pair bound. Takes no arguments and returns nothing; its
 *           0x20-byte frame keeps ra, s1 and s0.
 *
 * Naming evidence: 0x80143F03 is the shared front-side byte the family lifts
 *   statePackedWindowMatch and dispatchEntryMode read, the flag tester and
 *   flag bank are the shared 0x8015B5D4 / 0x80144F28 pair stateGateSatisfied
 *   names in this same target, and the calls all target this overlay own
 *   queueMarkerRun run emitter, so the body is the state-keyed entry that arms
 *   and lowers the front marker runs. No image word of this target holds this
 *   address and no jal in the payload targets it, so the body is reached by the
 *   overlay loader and takes no arguments.
 *
 * Shape evidence: the state-keyed arm order, the flag-gated loops and the
 *   byte loop counters follow this span own original bytes; one payload scan
 *   over out/binaries found these 548 bytes at offset 0xF04 in this payload
 *   alone, so no byte-identical twin exists to clone.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFrontMarkerRuns(
    void) {
  u8 i;

  if (frontSideRouteState == 0) {
    queueMarkerRun(D_801F4D94, 1);
    queueMarkerRun(D_801F4D94 + 5, 1);
  }
  if (frontSideRouteState == 1) {
    if (testSharedFlagBit((u32)&exeFlagBank, 0x7A) == 0) {
      for (i = 2; i < 4; i++) {
        queueMarkerRun(D_801F4D94 + i * 5, 1);
      }
    } else {
      for (i = 2; i < 4; i++) {
        queueMarkerRun(D_801F4D94 + i * 5, 0);
      }
    }
    if (testSharedFlagBit((u32)&exeFlagBank, 0x7B) == 0) {
      for (i = 4; i < 6; i++) {
        queueMarkerRun(D_801F4D94 + i * 5, 1);
      }
    } else {
      for (i = 4; i < 6; i++) {
        queueMarkerRun(D_801F4D94 + i * 5, 0);
      }
    }
    if (testSharedFlagBit((u32)&exeFlagBank, 0x7C) == 0) {
      for (i = 6; i < 8; i++) {
        queueMarkerRun(D_801F4D94 + i * 5, 1);
      }
    } else {
      for (i = 6; i < 8; i++) {
        queueMarkerRun(D_801F4D94 + i * 5, 0);
      }
    }
  }
  if (frontSideRouteState == 2) {
    queueMarkerRun(D_801F4DBC, 1);
  }
}
