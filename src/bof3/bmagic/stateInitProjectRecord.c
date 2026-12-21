#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's map
 * row g_battle_work as the other exact lifts of this overlay declare it. The
 * original re-materialises the cell before every store group that follows a
 * store issued through the loaded pointer, because such a store may republish
 * the cell; the reads of one group share the load that precedes them. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared pointer cell in main RAM, outside this overlay image and bound by the
 * target's generated undefined_syms_auto.txt. Its record supplies the work
 * record seed: byte 8 is copied into work byte 8 and the three words at 0x34,
 * 0x38 and 0x3C become the base of the work record position triplet. */
extern u8 *D_8014637C; /* @source 0x8014637C @kind unknown */

/* Shared battle work-record pointer in main RAM, outside this overlay image and
 * bound by the target's generated undefined_syms_auto.txt. This body reads its
 * words 0x34, 0x38 and 0x3C as the origin the scaled offsets are added to. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Scratchpad word 0x1F800004, the scratchpad phase cell the sampler pair
 * reads back after this body publishes it, kept address-anchored as a named
 * row the same way the sibling bmagic lifts declare this cell. */
extern u32 scratchpadAngleState; /* @source 0x1F800004 @kind data */

/* Scratchpad word at 0x1F800000 that carries the scaled offset of this step,
 * bound by the target's generated undefined_syms_auto.txt. The body publishes
 * it once and every later product reads the word back through a pointer local,
 * which is why the original keeps its base in a register across the two
 * sampler calls. */
extern s32 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */

/* Shared main-executable helpers, outside this payload and bound by the
 * target's generated undefined_funcs_auto.txt: 0x801DD350 is the zero-argument
 * record seed helper the payload calls with the work pointer in the argument
 * register, 0x801782FC and 0x801783C8 are the fixed-point samplers the product
 * `>> 12` below divides by, 0x8014D6B8 is the draw-step helper called with
 * selector 0, and 0x8017A138 is the angle helper whose answer becomes work word
 * 0x18. */
extern void func_801DD350(u8 *arg0); /* @source 0x801DD350 */
extern s32 mathSineFixed(s32 arg0); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 arg0); /* @source 0x801783C8 */
extern void selectActiveWorkSequence(s32 arg0); /* @source 0x8014D6B8 */
extern s32 func_8017A138(s32 arg0, s32 arg1); /* @source 0x8017A138 */

/* @source 0x801EF118
 * @behavior Work byte 9 countdown step of this overlay: the body decrements
 *           work byte 9 at byte width through the cell at 0x1F800044 and leaves
 *           when the truncated result is still nonzero. When the countdown
 *           reaches zero it loads the shared pointer cell at 0x8014637C, copies
 *           that record byte 8 into work byte 8, publishes 0x20000 into work
 *           word 0xC and zero into work word 0x10, and calls func_801DD350 with
 *           the work pointer. It then copies that record words 0x34, 0x38 and
 *           0x3C, each added to work word 0xC, work word 0x10 and the constant
 *           0x800000, into work words 0x34, 0x38 and 0x3C. From work byte 0xB it
 *           publishes `((b >> 3) << 4) + 0x20` at the scratchpad word 0x1F800000
 *           and `((((b & 7) << 1) + (b >> 3)) & 0xF) << 8` at the scratchpad
 *           word 0x1F800004, then calls mathSineFixed with that second value and
 *           stores the shared battle record word 0x34 plus the product of the
 *           sampler answer and the 0x1F800000 word into work word 0xC. It
 *           repeats that form with mathCosineFixed fed from the scratchpad word
 *           0x1F800004 and record word 0x38, then copies record word 0x3C into
 *           work word 0x14 and stores 0x1D into work byte 0x25. It finally
 *           stores 0xC0 at work byte 0x26, two 0x10000 words at work words 0x40
 *           and 0x44, zero at work byte 0x48, 2 at work byte 0x27, 1 at work
 *           byte 0x28, zero at work bytes 0x24, 0x5C, 0x5D, 0x5E, 0x5F, 0x2A,
 *           0x29-offset word 0x2C and byte 0x2B, with 4 at work byte 0x29, and
 *           calls selectActiveWorkSequence with selector 0. It then reads work words 0xC,
 *           0x34, 0x10 and 0x38, calls func_8017A138 with the two differences,
 *           stores 3 at work byte 9 and the answer at work word 0x18, stores 4
 *           at work byte 0xA and increments work byte 2. Takes no arguments and
 *           returns nothing; the 0x18-byte frame keeps $ra at 0x14 and $s0 at
 *           0x10, the saved register holding the shared record pointer across
 *           the calls. The countdown gate, the seed copy and the field sweep
 *           follow the statement order of the exact sibling
 *           checkDownHeadingHeader, which owns the same gate and the same work
 *           field set; every literal, offset, sampler and callee of this span
 *           comes from its own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateInitProjectRecord(void) {
  u8 *source;
  u8 *setupWork;
  u8 *motionWork;
  u8 *workC;
  u8 *workD;
  u8 *scaleWork;
  u8 *clearWork;
  u8 *readWork;
  u8 *headingWork;
  u8 *stepWork;
  s32 *scale;
  s32 kind;
  s32 heading;
  s32 value;

  if (--g_battle_work[9] == 0) {
    source = D_8014637C;
    g_battle_work[8] = source[8];
    setupWork = g_battle_work;
    *(u32 *)(setupWork + 0xC) = 0x20000;
    *(u32 *)(setupWork + 0x10) = 0;
    func_801DD350(setupWork);
    motionWork = g_battle_work;
    *(u32 *)(motionWork + 0x34) =
        *(u32 *)(source + 0x34) + *(u32 *)(motionWork + 0xC);
    *(u32 *)(motionWork + 0x38) =
        *(u32 *)(source + 0x38) + *(u32 *)(motionWork + 0x10);
    *(u32 *)(motionWork + 0x3C) = *(u32 *)(source + 0x3C) + 0x800000;
    scale = &scratchpadTypeFlagsTable;
    *scale = ((motionWork[0xB] >> 3) << 4) + 0x20;
    kind = ((((motionWork[0xB] & 7) << 1) + (motionWork[0xB] >> 3)) & 0xF) << 8;
    scratchpadAngleState = kind;
    value = mathSineFixed(kind) * *scale;
    workC = g_battle_work;
    *(u32 *)(workC + 0xC) = *(u32 *)(battleCurrentLocalWork + 0x34) + value;
    value = mathCosineFixed(scratchpadAngleState) * *scale;
    workD = g_battle_work;
    *(u32 *)(workD + 0x10) = *(u32 *)(battleCurrentLocalWork + 0x38) + value;
    *(u32 *)(workD + 0x14) = *(u32 *)(battleCurrentLocalWork + 0x3C);
    workD[0x25] = 0x1D;
    g_battle_work[0x26] = 0xC0;
    scaleWork = g_battle_work;
    *(u32 *)(scaleWork + 0x40) = 0x10000;
    *(u32 *)(scaleWork + 0x44) = 0x10000;
    scaleWork[0x48] = 0;
    g_battle_work[0x27] = 2;
    g_battle_work[0x28] = 1;
    g_battle_work[0x24] = 0;
    g_battle_work[0x5C] = 0;
    g_battle_work[0x5D] = 0;
    g_battle_work[0x5E] = 0;
    g_battle_work[0x5F] = 0;
    g_battle_work[0x2A] = 0;
    g_battle_work[0x29] = 4;
    clearWork = g_battle_work;
    *(u16 *)(clearWork + 0x2C) = 0;
    clearWork[0x2B] = 0;
    selectActiveWorkSequence(0);
    readWork = g_battle_work;
    heading =
        func_8017A138(*(s32 *)(readWork + 0xC) - *(s32 *)(readWork + 0x34),
                      *(s32 *)(readWork + 0x10) - *(s32 *)(readWork + 0x38));
    headingWork = g_battle_work;
    headingWork[9] = 3;
    stepWork = g_battle_work;
    *(s32 *)(headingWork + 0x18) = heading;
    stepWork[0xA] = 4;
    g_battle_work[2]++;
  }
}
