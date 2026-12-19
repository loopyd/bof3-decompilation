#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern s16 scratchpadAngleState; /* @source 0x1F800004 @kind data */
extern s32 D_801F0C68[]; /* @source 0x801F0C68 @kind data */
extern s32 mathSineFixed(s32 phase); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 phase); /* @source 0x801783C8 */

/* @source 0x801EFF88
 * @behavior Work-byte-2 handler of this overlay, entry one of the handler
 *           table at 0x801F0C78 that callInvokeHelpersSet indexes with work
 *           byte 2, so the payload holds no jal to it. Every frame it derives
 *           the 12-bit angle ((work byte 0xB - 2) & 0xF) << 8, publishes it in
 *           the scratchpad halfword at 0x1F800004 and samples the rotator pair
 *           at 0x801782FC and 0x801783C8 with that angle. It adds the first
 *           sample times 2 to work word 0x34 and the second sample times 2 to
 *           work word 0x38, adds work word 0x14 into word 0x3C and adds word
 *           0x20 into word 0x14, all through the work object reached from the
 *           scratchpad pointer cell at 0x1F800044. It then decrements unsigned
 *           work byte 9 in place and returns while that countdown is nonzero.
 *           On zero it reloads the cell, loads the signed word indexed by (work
 *           byte 0xB & 3) from the table at 0x801F0C68 into work word 0x14,
 *           seeds work byte 9 with 0x10, stores minus that word divided by 8
 *           (signed, rounded toward zero) into work word 0x20 and advances work
 *           byte 2 by one. Takes no arguments and returns nothing. The 0x18-byte
 *           frame keeps $ra and $s0. The angle cell publish, rotator sampling
 *           and signed division expansion follow the exact sibling
 *           projectSeedAngleScale; the statement order is this span's own.
 * @status partial
 * @match 89.19
 * @residual 66/74 instructions, 296-byte target; inner exponent table load copy and schedule differ at +0x00a4
 */
void projectIntegrateReseed(void) {
  s16 *angle;
  s32 direction;
  s32 sample;
  u8 *work;
  u8 *work2;
  s32 value;

  angle = &scratchpadAngleState;
  direction = (g_battle_work[0xB] - 2) & 0xF;
  *angle = (u8)direction << 8;
  sample = mathSineFixed(direction << 8);
  *(s32 *)(g_battle_work + 0x34) += sample * 2;
  sample = mathCosineFixed(*angle);
  work = g_battle_work;
  *(s32 *)(work + 0x38) += sample * 2;
  *(s32 *)(work + 0x3C) += *(s32 *)(work + 0x14);
  *(s32 *)(work + 0x14) += *(s32 *)(work + 0x20);
  if (--work[9] == 0) {
    work2 = g_battle_work;
    value = D_801F0C68[work2[0xB] & 3];
    *(s32 *)(work2 + 0x14) = value;
    work2[9] = 0x10;
    *(s32 *)(work2 + 0x20) = -(value / 8);
    g_battle_work[2]++;
  }
}
