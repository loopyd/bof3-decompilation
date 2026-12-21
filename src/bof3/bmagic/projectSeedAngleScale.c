#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */
extern s16 scratchpadAngleState; /* @source 0x1F800004 @kind data */
extern s32 D_801F0C68[]; /* @source 0x801F0C68 @kind data */
extern s32 mathSineFixed(s32 phase); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 phase); /* @source 0x801783C8 */

/* @source 0x801EFE48
 * @behavior Work-byte-2 handler of this overlay, entry zero of the handler
 *           table at 0x801F0C78 that callInvokeHelpersSet indexes with work
 *           byte 2, so the payload holds no jal to it. It reads the scratchpad
 *           work object through the pointer cell at 0x1F800044 and decrements
 *           its unsigned byte 9 in place, returning while that countdown stays
 *           nonzero. On zero it derives the 12-bit angle ((work byte 0xB - 2) &
 *           0xF) << 8, publishes it in the scratchpad halfword at 0x1F800004 and
 *           samples the rotator pair at 0x801782FC and 0x801783C8 with that
 *           angle. It sets work word 0x34 to record word 0x34 plus the first
 *           sample times 24 and work word 0x38 to record word 0x38 plus the
 *           second sample times 24, where the record pointer comes from
 *           0x801EB4E0, and copies record word 0x3C into work word 0x3C. It then
 *           loads the signed word indexed by (work byte 0xB & 3) from the table
 *           at 0x801F0C68 into work word 0x14, stores minus that word divided by
 *           16 (signed, rounded toward zero) into work word 0x20, sets work byte
 *           0x5E to 0x10, seeds work byte 9 with 0x20 and advances work byte 2
 *           by one. Takes no arguments and returns nothing. The 0x18-byte frame
 *           keeps $ra and $s0. The angle cell publish, rotator sampling and the
 *           two record/work pointer groups follow the exact siblings
 *           mathAngleRecordAccumulate and growProjectDecayAccumulate.
 * @status exact
 * @match 100.00
 * @residual none
 */
void projectSeedAngleScale(void) {
  s16 *angle;
  s32 direction;
  s32 sample;
  u8 *record;
  u8 *work;
  u8 *record2;
  u8 *work2;
  s32 value;

  if (--g_battle_work[9] == 0) {
    angle = &scratchpadAngleState;
    direction = (g_battle_work[0xB] - 2) & 0xF;
    *angle = (u8)direction << 8;
    sample = mathSineFixed(direction << 8);
    record = battleCurrentLocalWork;
    work = g_battle_work;
    *(s32 *)(work + 0x34) = *(s32 *)(record + 0x34) + sample * 24;
    sample = mathCosineFixed(*angle);
    record2 = battleCurrentLocalWork;
    work2 = g_battle_work;
    *(s32 *)(work2 + 0x38) = *(s32 *)(record2 + 0x38) + sample * 24;
    *(s32 *)(work2 + 0x3C) = *(s32 *)(record2 + 0x3C);
    value = D_801F0C68[work2[0xB] & 3];
    *(s32 *)(work2 + 0x14) = value;
    *(s32 *)(work2 + 0x20) = -(value / 16);
    work2[0x5E] = 0x10;
    g_battle_work[9] = 0x20;
    g_battle_work[2]++;
  }
}
