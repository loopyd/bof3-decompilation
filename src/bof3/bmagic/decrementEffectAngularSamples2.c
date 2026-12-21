#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */
extern s16 scratchpadTypeFlagsTable; /* @source 0x1F800000 @kind data */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC @kind function */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 @kind function */
extern void selectActiveWorkSequence(u8 value); /* @source 0x8014D6B8 @kind function */

/* @source 0x801EF5BC
 * @behavior Work-byte-1 handler entry 6 of the run based at 0x801EF8A0. It
 *           decrements the scratchpad work object's unsigned byte 9 with a
 *           byte-width read-modify-write and returns while the truncated result
 *           is nonzero. On zero it takes the work object's unsigned byte 0xB
 *           masked with 7 and shifted left nine as an angle, publishes the
 *           halfword to the scratchpad halfword at 0x1F800000 and passes the
 *           same shifted value to the angular sample helper mathSineFixed. It
 *           adds that sample times twelve to word 0x34 of the shared battle work
 *           record read through 0x801EB4E0 and stores the sum into work word
 *           0x34. It reloads the scratchpad halfword signed, passes it to
 *           mathCosineFixed and adds the second sample times twelve to the shared
 *           record word 0x38 into work word 0x38. It then adds 0x01800000 to the
 *           shared record word 0x3C into work word 0x3C, seeds work byte 0x25
 *           with 0x1D, byte 0x27 with 0xA0, bytes 0x24 and 0x29 with 4 and byte
 *           0x2B with 1, clears work halfword 0x2C and work bytes 0x26, 0x28,
 *           0x2A and 0x5C through 0x5F, submits work byte 0xB modulo three to
 *           the shared helper selectActiveWorkSequence and advances work byte 2. Each
 *           pointer group re-reads the scratchpad cell. Takes no arguments and
 *           returns nothing; the 0x18-byte frame keeps ra at 0x14 and s0 at 0x10
 *           across the calls. The roles of the work fields, of the shared helper
 *           and of the two seeds remain address- and offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementEffectAngularSamples(void) {
  u8 *work;
  u8 *tail;
  s16 *sampleWord;
  s16 angle;
  s32 sample;
  s32 tailWord;

  work = g_battle_work;
  if (--work[9] != 0) {
    return;
  }
  sampleWord = &scratchpadTypeFlagsTable;
  angle = g_battle_work[0xB];
  angle &= 7;
  *sampleWord = angle << 9;
  sample = mathSineFixed(angle << 9);
  *(s32 *)(g_battle_work + 0x34) =
      *(s32 *)(battleCurrentLocalWork + 0x34) + sample * 12;
  sample = mathCosineFixed(*sampleWord);
  *(s32 *)(g_battle_work + 0x38) =
      *(s32 *)(battleCurrentLocalWork + 0x38) + sample * 12;
  tailWord = *(s32 *)(battleCurrentLocalWork + 0x3C);
  work = g_battle_work;
  work[0x25] = 0x1D;
  tail = g_battle_work;
  *(s32 *)(work + 0x3C) = tailWord + 0x1800000;
  tail[0x26] = 0;
  g_battle_work[0x27] = 0xA0;
  g_battle_work[0x28] = 0;
  g_battle_work[0x5D] = 0;
  g_battle_work[0x5E] = 0;
  g_battle_work[0x5F] = 0;
  g_battle_work[0x5C] = 0;
  g_battle_work[0x2A] = 0;
  g_battle_work[0x29] = 4;
  g_battle_work[0x24] = 4;
  work = g_battle_work;
  work[0x2B] = 0x01;
  ((u16 *)work)[0x16] = 0;
  selectActiveWorkSequence((u32)g_battle_work[0xB] % 3);
  g_battle_work[2]++;
}
