#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map row g_battle_work. The body reads the cell once for the heading byte,
 * once for the word 0x34 update, once for the word group through word 0x3E,
 * and once more before each cleared byte, matching every materialisation the
 * original emits. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer in main RAM, outside this overlay's
 * image, so Splat binds it through this target's generated auto-symbol row.
 * Only its byte 0xB is decremented here. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Scratchpad angle halfword at 0x1F800004. The original folds the base once
 * into $s0 and stores work byte 0xB shifted left seven into it at halfword
 * width, then reads the signed halfword back for the second rotator. */
extern s16 scratchpadAngleState; /* @source 0x1F800004 @kind data */

/* Shared rotator pair at 0x801782FC and 0x801783C8: the sine and cosine
 * samples of a 12-bit turn. Each returned sample is passed through the
 * left-twelve then right-arithmetic-twelve shift pair before it is added to
 * the work position pair. Both are called with the shifted angle alone. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */

/* @source 0x801EF138
 * @behavior Overlay work-byte-2 handler, entry one of the pointer run at
 *           0x801EF720 that dispatchDrawPop (0x801EEF34) indexes with the work
 *           record byte 0x2; no jal word in the payload names this address.
 *           It loads the scratchpad work-object pointer cell 0x1F800044 once,
 *           takes work byte 0xB masked with 0x1F as the heading, publishes
 *           that heading shifted left seven into the scratchpad halfword at
 *           0x1F800004 at halfword width, and samples 0x801782FC at the same
 *           shifted heading. The returned sample is shifted left 12 and then
 *           right arithmetic 12 and added in place to work word 0x34 over a
 *           fresh cell read. The second rotator 0x801783C8 receives the
 *           signed halfword read back from 0x1F800004, and its sample through
 *           the same shift pair is added in place to work word 0x38 through a
 *           fresh cell read; that read also adds work word 0x20 into work word
 *           0x14 and adds the updated word 0x14 at halfword width into work
 *           halfword 0x3E. It then compares work byte 9 with 0x10: while the
 *           byte differs it increments work byte 9 by one; when it equals
 *           0x10 it decrements work byte 0xA at byte width and, if the
 *           truncated stored byte reaches zero, decrements shared record byte
 *           0xB at 0x801EB4E0 and clears work bytes 0x0 through 0x4, each of
 *           the five stores over its own cell read. Takes no arguments,
 *           returns nothing, and the 0x18-byte frame keeps $ra at 0x14 and
 *           $s0 at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStepPoseCountdown(void) {
    u8 *work;
    u8 *work2;
    u8 *work3;
    s16 *angle;
    s32 direction;
    s32 sample;

    work = g_battle_work;
    angle = &scratchpadAngleState;
    direction = work[0xB] & 0x1F;
    *angle = (u8)direction << 7;
    sample = mathSineFixed(direction << 7);
    work2 = g_battle_work;
    *(s32 *)(work2 + 0x34) += (sample << 12) >> 12;
    sample = mathCosineFixed(*angle);
    work3 = g_battle_work;
    *(s32 *)(work3 + 0x38) += (sample << 12) >> 12;
    *(s32 *)(work3 + 0x14) += *(s32 *)(work3 + 0x20);
    *(u16 *)(work3 + 0x3E) += *(s32 *)(work3 + 0x14);
    if (work3[9] != 0x10) {
        work3[9]++;
    } else {
        if (--work3[0xA] == 0) {
            battleCurrentLocalWork[0xB]--;
            g_battle_work[0] = 0;
            g_battle_work[1] = 0;
            g_battle_work[2] = 0;
            g_battle_work[3] = 0;
            g_battle_work[4] = 0;
        }
    }
}
