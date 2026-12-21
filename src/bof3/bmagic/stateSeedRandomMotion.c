#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The original re-reads the cell after each call and
 * before every store group because a store through the loaded pointer may
 * alias it. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle record pointer cell at 0x801EB4E0, outside this overlay image
 * and bound by this target's generated undefined-syms map. Words 0x34, 0x38
 * and 0x3C feed the work motion triple. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Scratchpad angle halfword at 0x1F800004: the published angle from work byte
 * 0xB and the signed sample input for the second rotator. */
extern s16 scratchpadAngleState; /* @source 0x1F800004 @kind data */

/* Shared main-executable phase samplers, bound by this target's generated
 * undefined-funcs map; the first samples the published angle and the second
 * the scratchpad halfword itself. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */

/* Shared random generator used for the speed pair and the three signed tint
 * bytes. */
extern int rand(void);

/* @source 0x801EFA18
 * @behavior Entry 10 (index 10, word at 0x801EEC2C) of the thirteen-word code
 *           pointer run at 0x801EEC04 that dispatchWorkState copies into its
 *           own frame and calls through work byte 1 scaled by four, so no jal
 *           in the payload names this body. It pre-decrements work byte 9 at
 *           byte width and returns while that countdown is nonzero. At zero it
 *           sets work word 0x0C to 8, takes work byte 0xB masked with 15 as
 *           the angle, publishes that angle shifted left eight to scratchpad
 *           halfword 0x1F800004, and samples 0x801782FC at the angle and
 *           0x801783C8 at the signed scratchpad halfword. Each sample times
 *           work word 0x0C offsets shared record words 0x34 and 0x38 into
 *           work words 0x34 and 0x38, and shared record word 0x3C biased by
 *           0x800000 replaces work word 0x3C. It seeds work word 0x14 with a
 *           masked rand() value in [0x200000, 0x300000) and work word 0x20
 *           with that value divided by 16, seeds work bytes 0x5D through 0x5F
 *           with masked rand() values plus 6, clears work byte 9, sets work
 *           byte 0xA to 0x10 and advances work byte 2. The work cell is
 *           re-read after every call and before each byte store group. Takes
 *           no arguments and returns nothing; the 0x18-byte frame keeps $ra at
 *           0x14 and $s0 at 0x10. Shape evidence: this body is the exact
 *           family sibling stateSeedRandomPose without that sibling's request
 *           of requestResourceSelector(0x101) when work byte 0xB is clear; the payload
 *           comparison of all 398 binaries under out/binaries found only this
 *           target's own offset 0xE18, so no byte-identical twin exists and
 *           the clone route was declined. The roles of the work fields stay
 *           offset-based.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedRandomMotion(void) {
    u8 *work;
    u8 *work2;
    u8 *work3;
    u8 *work4;
    s16 *angle;
    s32 direction;
    s32 sample;
    s32 speed;

    work = g_battle_work;
    if (--work[9] != 0) {
        return;
    }
    work2 = g_battle_work;
    angle = &scratchpadAngleState;
    direction = work2[0xB] & 15;
    *(s32 *)(work2 + 0x0C) = 8;
    *angle = (u8)direction << 8;
    sample = mathSineFixed(direction << 8);
    work3 = g_battle_work;
    *(s32 *)(work3 + 0x34) = *(s32 *)(battleCurrentLocalWork + 0x34) + sample * *(s32 *)(work3 + 0x0C);
    sample = mathCosineFixed(*angle);
    work4 = g_battle_work;
    *(s32 *)(work4 + 0x38) = *(s32 *)(battleCurrentLocalWork + 0x38) + sample * *(s32 *)(work4 + 0x0C);
    *(s32 *)(work4 + 0x3C) = *(s32 *)(battleCurrentLocalWork + 0x3C) + 0x800000;
    speed = (rand() & 3) << 20;
    speed += 0x200000;
    *(s32 *)(g_battle_work + 0x14) = speed;
    *(s32 *)(g_battle_work + 0x20) = speed / 16;
    g_battle_work[0x5D] = (rand() & 7) + 6;
    g_battle_work[0x5E] = (rand() & 7) + 6;
    g_battle_work[0x5F] = (rand() & 7) + 6;
    g_battle_work[9] = 0;
    g_battle_work[0xA] = 0x10;
    g_battle_work[2]++;
}
