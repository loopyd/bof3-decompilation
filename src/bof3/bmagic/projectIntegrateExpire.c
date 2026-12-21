#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */
extern s16 scratchpadAngleState; /* @source 0x1F800004 @kind data */
extern void stateClearWorkHead(void); /* @source 0x801F0BF0 @kind function */
extern s32 mathSineFixed(s32 phase); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 phase); /* @source 0x801783C8 */

/* @source 0x801F00B0
 * @behavior Work-byte-2 handler of this overlay, entry two of the handler
 *           table at 0x801F0C78 that callInvokeHelpersSet indexes with work
 *           byte 2, so the payload holds no jal to it. Every frame it derives
 *           the 12-bit angle ((work byte 0xB - 2) & 0xF) << 8, publishes it in
 *           the scratchpad halfword at 0x1F800004 and samples the rotator pair
 *           at 0x801782FC and 0x801783C8 with that angle. It adds the first
 *           sample to work word 0x34 and the second sample to work word 0x38,
 *           adds work word 0x14 into word 0x3C and adds word 0x20 into word
 *           0x14, all through the work object reached from the scratchpad
 *           pointer cell at 0x1F800044. It then decrements the signed work byte
 *           0x5E in place when that byte is nonzero (lb / beqz / addiu -1 / sb).
 *           It reloads the cell, decrements unsigned work byte 9 in place and
 *           returns while that countdown is nonzero. On zero it reloads the
 *           shared record pointer at 0x801EB4E0, decrements its byte 0xB and
 *           calls stateClearWorkHead (0x801F0BF0) with no arguments, the store
 *           filling that call's delay slot. Takes no arguments and returns
 *           nothing. The 0x20-byte frame keeps $ra and $s0. The angle cell
 *           publish, rotator sampling and word accumulation follow the exact
 *           siblings projectIntegrateReseed and projectSeedAngleScale; the
 *           signed byte 0x5E decrement follows the exact sibling
 *           decrementTintGlobalIs.
 * @status exact
 * @match 100.00
 * @residual none
 */
void projectIntegrateExpire(void) {
  s16 *angle;
  s32 direction;
  s32 sample;
  u8 *work;
  s8 channel;

  angle = &scratchpadAngleState;
  direction = (g_battle_work[0xB] - 2) & 0xF;
  *angle = (u8)direction << 8;
  sample = mathSineFixed(direction << 8);
  *(s32 *)(g_battle_work + 0x34) += sample;
  sample = mathCosineFixed(*angle);
  work = g_battle_work;
  *(s32 *)(work + 0x38) += sample;
  *(s32 *)(work + 0x3C) += *(s32 *)(work + 0x14);
  *(s32 *)(work + 0x14) += *(s32 *)(work + 0x20);
  channel = ((s8 *)work)[0x5E];
  if (channel != 0) {
    ((s8 *)work)[0x5E] = channel - 1;
  }
  if (--g_battle_work[9] == 0) {
    battleCurrentLocalWork[0xB]--;
    stateClearWorkHead();
  }
}
