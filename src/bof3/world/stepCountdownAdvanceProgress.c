#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell. The original re-reads the cell through
 * its own address load after each store group, so every access goes through
 * the named pointer cell instead of one long-lived base.
 * @source 0x1F800044 @kind data
 */
extern u8* scratchpadWorkPointer;

/* Pointer cell of the shared front record in the main executable. This body
 * loads the cell into a local for the opening resource request, then re-reads
 * the cell for the increment, and loads the cell at the two final arms. The
 * record's byte 0x02 selects the requested resource and its halfword 0x0A is
 * lowered by 2 in the other final arm.
 * @source 0x80148210 @kind data
 */
extern u8* workCounterRecordState; /* @source 0x80148210 */

/* Four-byte table inside this payload's textbin row stateHandlerData, indexed by
 * bits 2-3 of the front record's byte 0x02 to supply the resource id passed to
 * the shared request helper. Its role is not established inside the payload,
 * so the table stays address-anchored and is bound at the word the scaled
 * index adds to.
 * @source 0x801F43AC @kind table
 */
extern u8 D_801F43AC[];

/* Shared scenario progress byte of the main executable. The target composes
 * config/targets/shared/symbols.txt, which already binds 0x80146864, so the
 * declaration reuses that row and adds no target-map entry. The original
 * materialises the cell address once with lui/addiu into a pointer local and
 * then reads and writes it through that base.
 * @source 0x80146864 @kind data
 */
extern u8 g_ScenarioProgress;

/* Shared main-executable resource request: the first argument is the resource
 * id and the second one the mode or unit count it is requested with.
 * @source 0x8014D6DC
 */
extern void func_8014D6DC(s32 resource, s32 mode);

/* @source 0x801F2FFC
 * @behavior Handler entry 4 of the thirteen-word code-pointer run at
 *           0x801F4268 inside the reviewed textbin row stateHandlerData, so no jal in
 *           this payload names it. It lowers the scratch work record's halfword
 *           0x3E by 0x10, then reads the shared front record's byte 0x02 into a
 *           byte local: while that byte is below 0x80 and divisible by 4 it
 *           requests resource D_801F43AC[(byte >> 2) & 3] through the shared
 *           helper func_8014D6DC with the work record's halfword 0x58 lowered
 *           by 2 and masked to 0xFFFF as the mode. It then re-reads the front
 *           record and increments its byte 0x02. While the signed halfword
 *           0x3E reads below -0x280 it lowers each of the three signed level
 *           bytes 0x5D, 0x5E and 0x5F by 1, each guarded so it stops at -0x80
 *           and each through its own fresh load of the scratchpad cell. When
 *           the signed halfword 0x3E reads -0xA00 it advances the shared
 *           scenario progress byte g_ScenarioProgress by 1. Finally, when that
 *           halfword reads at or above -0xC7F it lowers the front record's
 *           halfword 0x0A by 2, and below -0xC7F it clears the front record's
 *           byte 0x02. Takes no arguments and returns nothing; the 0x30-byte
 *           frame keeps only $ra at 0x28 across the one call, and the frame
 *           setup is scheduled after the body's first scratchpad cell read.
 * @status exact
 * @match 100.00
 * @residual none
 *
 * Shape notes from the original bytes: loading workCounterRecordState into a pointer local
 * before the work halfword store, then using the direct cell for the increment
 * and the final arms, reproduces the original interleaved scheduling and the
 * two $v0/$v1 pointer assignments. The increment and the final threshold test
 * select their two arms in the original order only with the at-or-above
 * comparison first; reversing that test measured 93/104 instructions. The
 * level triple uses the same guarded decrement shape as the exact
 * stepDownLevelTriple lift at emi/world04/area174/13 0x801F3FFC, with this
 * body's own -0x7F guard bound and 1-unit step.
 */
void stepCountdownAdvanceProgress(
    void) {
  u8 phase;
  u8* progress;
  u8* shared;

  shared = workCounterRecordState;
  *(u16*)(scratchpadWorkPointer + 0x3e) -= 0x10;
  phase = shared[2];
  if (phase < 0x80 && (phase & 3) == 0) {
    func_8014D6DC(D_801F43AC[(phase >> 2) & 3],
                  (*(u16*)(scratchpadWorkPointer + 0x58) - 2) & 0xffff);
  }
  workCounterRecordState[2]++;
  if (*(s16*)(scratchpadWorkPointer + 0x3e) < -0x280) {
    if (*(s8*)(scratchpadWorkPointer + 0x5d) >= -0x7f) {
      *(s8*)(scratchpadWorkPointer + 0x5d) -= 1;
    }
    if (*(s8*)(scratchpadWorkPointer + 0x5e) >= -0x7f) {
      *(s8*)(scratchpadWorkPointer + 0x5e) -= 1;
    }
    if (*(s8*)(scratchpadWorkPointer + 0x5f) >= -0x7f) {
      *(s8*)(scratchpadWorkPointer + 0x5f) -= 1;
    }
  }
  if (*(s16*)(scratchpadWorkPointer + 0x3e) == -0xa00) {
    progress = &g_ScenarioProgress;
    (*progress)++;
  }
  if (*(s16*)(scratchpadWorkPointer + 0x3e) >= -0xc7f) {
    *(u16*)(workCounterRecordState + 0xa) -= 2;
  } else {
    workCounterRecordState[2] = 0;
  }
}
