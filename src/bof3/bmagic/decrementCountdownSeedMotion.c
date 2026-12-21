#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

extern s16 scratchpadAngleState; /* @source 0x1F800004 @kind data */

extern u8 tintSeedTable[]; /* @source 0x801EF76C @kind data */
extern u8 D_801EF76D[]; /* @source 0x801EF76D @kind data */
extern u8 D_801EF76E[]; /* @source 0x801EF76E @kind data */

extern s32 mathSineFixed(s32 phase); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 phase); /* @source 0x801783C8 */

extern int rand(void);

/* @source 0x801EEFBC
 * @behavior Work-object step handler of this overlay: entry 1 of the
 *           four-word handler table based at 0x801EF784 that the byte-1
 *           dispatcher callStateTablef784 indexes with work object byte 1, and
 *           entry 0 of the sub-run based at 0x801EF788 that dispatchWorkSubstep
 *           indexes with work object byte 2. It pre-decrements work byte 9 at
 *           byte width and returns while that countdown stays non-zero.
 *           At zero it reloads the work pointer cell at 0x1F800044 for the
 *           angle, takes work byte 0xB masked with 15 shifted left eight as the
 *           phase and publishes it to scratchpad halfword 0x1F800004, samples
 *           mathSineFixed with that phase and adds the sample shifted left 15
 *           then right 12 to the shared record word 0x34 into work word 0x34,
 *           samples mathCosineFixed with the signed scratchpad halfword and adds
 *           the same shift of that answer to shared record word 0x38 into work
 *           word 0x38, and copies shared record word 0x3C biased by 0x4800000
 *           into work word 0x3C. One rand call indexes the 24-byte
 *           three-channel table at 0x801EF76C by (rand() & 7) * 3 and copies
 *           its three bytes from 0x801EF76C, 0x801EF76D and 0x801EF76E into
 *           work bytes 0x5D, 0x5E and 0x5F. Finally it re-seeds the work
 *           object with word 0x14 = 0x80, word 0x20 = -0x10, byte 9 = 8, byte
 *           0xA = 2 and increments work byte 2, advancing dispatchWorkSubstep
 *           to its next sub-handler. The 0x18-byte frame keeps $ra at 0x14 and
 *           $s0 at 0x10; takes no arguments and returns nothing. Roles of work
 *           fields beyond these evidenced accesses stay offset-anchored.
 *           The first gate matched all 97 instructions and 388 bytes on this
 *           transcription; the work pointer cell is bound as g_battle_work,
 *           scratchpad halfword 0x1F800004 as s16, the shared record pointer
 *           as battleCurrentLocalWork and the three table byte bases as tintSeedTable,
 *           D_801EF76D and D_801EF76E, each reloaded where the original reads
 *           it.
 * @status exact
 * @match 100.00
 * @residual none
 */
void decrementCountdownSeedMotion(void) {
  u8 *work;
  u8 *work2;
  u8 *work3;
  u8 *work4;
  u8 *work5;
  u8 *work6;
  u8 *work7;
  s16 *angle;
  s32 direction;
  s32 sample;
  s32 index;

  work = g_battle_work;
  if (--work[9] != 0) {
    return;
  }
  work2 = g_battle_work;
  angle = &scratchpadAngleState;
  direction = work2[0xB] & 15;
  *angle = (u8)direction << 8;
  sample = mathSineFixed(direction << 8);
  work3 = g_battle_work;
  *(s32 *)(work3 + 0x34) =
      *(s32 *)(battleCurrentLocalWork + 0x34) + ((sample << 15) >> 12);
  sample = mathCosineFixed(*angle);
  work4 = g_battle_work;
  *(s32 *)(work4 + 0x38) =
      *(s32 *)(battleCurrentLocalWork + 0x38) + ((sample << 15) >> 12);
  *(s32 *)(work4 + 0x3C) = *(s32 *)(battleCurrentLocalWork + 0x3C) + 0x4800000;
  index = (rand() & 7) * 3;
  g_battle_work[0x5D] = tintSeedTable[index];
  g_battle_work[0x5E] = D_801EF76D[index];
  g_battle_work[0x5F] = D_801EF76E[index];
  work5 = g_battle_work;
  *(s32 *)(work5 + 0x14) = 0x80;
  *(s32 *)(work5 + 0x20) = -0x10;
  work5[9] = 8;
  work6 = g_battle_work;
  work6[0xA] = 2;
  work7 = g_battle_work;
  work7[2]++;
}
