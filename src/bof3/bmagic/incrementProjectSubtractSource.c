#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */
extern s32 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern s32 scratchpadAngleState; /* @source 0x1F800004 @kind data */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC */
extern void clearQueuedSlotState(void); /* @source 0x801E5988 @kind data */

/* @source 0x801F0314
 * @behavior Increment work byte B and word 0x0C, publish the new word masked
 *           with 0x7F and shifted left five at scratchpad word 4, and publish
 *           radius 24 at scratchpad word 0. Sample 0x801783C8 and 0x801782FC
 *           at that angle and add each sample times the radius to the source
 *           record words 0x34 and 0x38, storing the pair in the work record.
 *           Subtract two from work byte A modulo 256, then re-read byte A.
 *           When zero, increment source record byte B and call 0x801E5988,
 *           whose role is unknown. The entry is published at table word
 *           0x801F09CC, takes no arguments and returns nothing.
 *           Record field roles remain offset-based.
 * @status exact
 * @match 100.00
 * @residual none
 */
void incrementProjectSubtractSource(void) {
    u8 *work;
    u8 *tail;
    u8 *test;
    s32 *angle;
    s32 turn;
    s32 sample;
    u32 position;
    s32 step;
    u8 countdown;

    g_battle_work[0xB]++;
    work = g_battle_work;
    turn = FIELD_REF(s32, work, 0xC) + 1;
    angle = &scratchpadAngleState;
    FIELD_REF(s32, work, 0xC) = turn;
    *angle = (turn & 0x7F) << 5;
    scratchpadTypeFlagsTable = 0x18;
    sample = mathCosineFixed(*angle);
    FIELD_REF(u32, g_battle_work, 0x34) =
        FIELD_REF(u32, battleCurrentLocalWork, 0x34) + sample * scratchpadTypeFlagsTable;
    sample = mathSineFixed(*angle);
    step = sample * scratchpadTypeFlagsTable;
    tail = g_battle_work;
    position = FIELD_REF(u32, battleCurrentLocalWork, 0x38);
    countdown = tail[0xA] - 2;
    tail[0xA] = countdown;
    test = g_battle_work;
    FIELD_REF(u32, tail, 0x38) = position + step;
    if (test[0xA] == 0) {
        battleCurrentLocalWork[0xB]++;
        clearQueuedSlotState();
    }
}
