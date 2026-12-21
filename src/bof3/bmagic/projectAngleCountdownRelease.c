#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell, bound at 0x1F800044 by this target's map
 * row g_battle_work. The original re-materialises the cell before every store
 * group because a store through the loaded pointer may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Scratchpad angle halfword at 0x1F800004. The original keeps a pointer to this
 * cell in a saved register, stores the shifted work byte 0xB through it and
 * hands the same cell to the cosine sampler. */
extern s16 scratchpadAngleState; /* @source 0x1F800004 @kind data */

/* Shared battle work record pointer in main RAM, outside this overlay image and
 * already bound by this target's generated undefined_syms_auto.txt. Words 0x34
 * and 0x38 are the record's published position pair, and byte 0xB is the shared
 * countdown the release arm decrements. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Shared main-executable rotation sampler and its cosine-complement twin. Both
 * take a 12-bit angle and return the fixed-point sample the `>> 12` products
 * below divide by; the addresses are outside this payload and already bound by
 * the target's generated undefined_funcs_auto.txt. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */

/* Shared main-executable helper that releases the queued slot state. */
extern void clearQueuedSlotState(void); /* @source 0x801E5988 */

/* @source 0x801F0070
 * @behavior Per-frame position pair step of this overlay. It reads the
 *           scratchpad work object through the pointer cell at 0x1F800044,
 *           advances the work word at 0xC by one, writes the work byte 0xB
 *           shifted left nine into the scratchpad angle halfword at 0x1F800004
 *           and takes the signed halfword form of that angle into the shared
 *           rotation sampler mathSineFixed. It re-reads the cell and publishes
 *           the sample product of that angle and work word 0xC on top of the
 *           shared record word 0x34 into work word 0x34. The cosine twin
 *           mathCosineFixed samples the angle cell and, after one more read of the
 *           cell, its product on top of record word 0x38 is published into work
 *           word 0x38 before that same cell supplies the countdown byte 0xA: the
 *           byte is then decremented with a byte-width read-modify-write and
 *           tested, and its
 *           zero arm re-reads the shared record pointer at 0x801EB4E0,
 *           decrements its byte 0xB and calls the shared helper
 *           clearQueuedSlotState with the store in the call's delay slot. Takes
 *           no arguments, returns nothing and reads or writes no other state.
 *           The projection, the pointer locals and the scratchpad angle cell
 *           follow the exact sibling incrementProjectPairAngle of this same
 *           target, whose body is this one with the byte-9 countdown and the
 *           byte-2 advance in place of the byte-0xA countdown and the release
 *           arm here.
 * @status exact
 * @match 100.00
 * @residual none
 */
void projectAngleCountdownRelease(void) {
  u8 *work;
  u8 *work2;
  u8 *work3;
  s16 *angle;
  s32 direction;
  s32 sample;
  u8 counter;

  work = g_battle_work;
  angle = &scratchpadAngleState;
  direction = work[0xB];
  *(s32 *)(work + 0x0C) += 1;
  *angle = direction << 9;
  sample = mathSineFixed((s16)(direction << 9));
  work2 = g_battle_work;
  *(s32 *)(work2 + 0x34) = *(s32 *)(battleCurrentLocalWork + 0x34) + sample * *(s32 *)(work2 + 0x0C);
  sample = mathCosineFixed(*angle);
  work3 = g_battle_work;
  *(s32 *)(work3 + 0x38) = *(s32 *)(battleCurrentLocalWork + 0x38) + sample * *(s32 *)(work3 + 0x0C);
  counter = work3[0xA] - 1;
  work3[0xA] = counter;
  if (counter == 0) {
    battleCurrentLocalWork[0xB]--;
    clearQueuedSlotState();
  }
}
