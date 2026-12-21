#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

extern s16 scratchpadAngleState; /* @source 0x1F800004 @kind data */

extern s32 mathSineFixed(s32 phase); /* @source 0x801782FC */
extern s32 mathCosineFixed(s32 phase); /* @source 0x801783C8 */

/* @source 0x801EF1C8
 * @behavior Work-object step handler of this overlay: entry 3 of the four-word
 *           handler table based at 0x801EF784 that callStateTablef784 indexes
 *           with work object byte 1, and entry 2 of the sub-run based at
 *           0x801EF788 that dispatchWorkSubstep indexes with work object byte
 *           2. It reads the work pointer cell at 0x1F800044 and takes work byte
 *           0xB masked with 15 as the direction, publishes that direction
 *           shifted left eight into scratchpad halfword 0x1F800004, samples
 *           mathSineFixed at the shifted direction and adds the sample shifted
 *           left 12 then right 12 to work word 0x34, samples mathCosineFixed at
 *           the signed scratchpad halfword and adds the same shift of that
 *           answer to work word 0x38. Through one further cell read it adds
 *           work word 0x20 into word 0x14 and word 0x14 into unsigned halfword
 *           0x3E, then decrements work byte 0xA at byte width and tests the
 *           stored count masked to a byte. Only when that count reaches zero
 *           does it read the shared record pointer at 0x801EB4E0, decrement
 *           record byte 0xB by one at byte width, and clear work bytes 0x00
 *           through 0x04, re-reading the pointer cell before each byte store.
 *           The 0x18-byte frame keeps $ra at 0x14 and $s0 at 0x10; takes no
 *           arguments and returns nothing. Roles of the work and record fields
 *           beyond these accesses stay offset-anchored.
 *           The first gate matched all 74 instructions and 296 bytes on this
 *           transcription; the work pointer cell is bound as g_battle_work,
 *           scratchpad halfword 0x1F800004 as s16 and the shared record
 *           pointer as battleCurrentLocalWork, each read at its original reload point.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advancePositionCountdownClear(void) {
  u8 *work;
  u8 *work2;
  u8 *work3;
  s16 *angle;
  s32 direction;
  s32 sample;
  u8 count;

  work = g_battle_work;
  angle = &scratchpadAngleState;
  direction = work[0xB] & 15;
  *angle = (u8)direction << 8;
  sample = mathSineFixed(direction << 8);
  work2 = g_battle_work;
  *(s32 *)(work2 + 0x34) += ((sample << 12) >> 12);
  sample = mathCosineFixed(*angle);
  work3 = g_battle_work;
  *(s32 *)(work3 + 0x38) += ((sample << 12) >> 12);
  *(s32 *)(work3 + 0x14) += *(s32 *)(work3 + 0x20);
  *(u16 *)(work3 + 0x3E) += *(s32 *)(work3 + 0x14);
  count = (u8)(work3[0xA] - 1);
  work3[0xA] = count;
  if (count == 0) {
    battleCurrentLocalWork[0xB]--;
    g_battle_work[0] = 0;
    g_battle_work[1] = 0;
    g_battle_work[2] = 0;
    g_battle_work[3] = 0;
    g_battle_work[4] = 0;
  }
}
