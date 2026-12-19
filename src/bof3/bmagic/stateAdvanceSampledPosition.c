#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map as g_battle_work. The original re-reads the cell with a fresh lui / lw
 * pair after every call and before the byte-0x0A test because the stores made
 * through the loaded pointer may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Overlay-family angular samplers at 0x801782FC and 0x801783C8: each takes the
 * twelve-bit phase held in work word 0x14 and answers one axis sample in the
 * fixed-point scale this body shifts left three and right twelve. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC @kind function */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 @kind function */

/* @source 0x801EF628
 * @behavior Work-byte-2 step handler, entry 1 of the three-entry code-pointer
 *           run at 0x801EFC44 that the handler at 0x801EF404 calls through
 *           work byte 2, so no jal in the payload names this span. It reads the
 *           work object at 0x1F800044, passes work word 0x14 to the sampler
 *           0x801782FC and adds that sample shifted left 3 then right 12 to
 *           work halfword 0x2E. It then passes the same work word 0x14 to the
 *           paired sampler 0x801783C8, increments work byte 9 modulo 256, and
 *           adds the second sample shifted left 3 then right 12 to work
 *           halfword 0x30. Finally it adds 4 to work byte 0x0A modulo 256 and,
 *           only when the truncated byte equals 0x10, re-reads the pointer cell
 *           and increments work byte 2, advancing the handler table. The
 *           0x18-byte frame keeps only $ra at 0x10 across the two calls. Takes
 *           no arguments and returns nothing. The roles of the work position
 *           pair 0x2E/0x30 and of work bytes 9, 0x0A and 2 stay offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAdvanceSampledPosition(void) {
  u8 *work;
  u8 *work2;
  u8 *next;
  s32 sample;

  sample = mathSineFixed(*(s32 *)(g_battle_work + 0x14));
  work = g_battle_work;
  *(u16 *)(work + 0x2E) += (sample << 3) >> 12;
  sample = mathCosineFixed(*(s32 *)(work + 0x14));
  work2 = g_battle_work;
  work2[9]++;
  next = g_battle_work;
  *(u16 *)(work2 + 0x30) += (sample << 3) >> 12;
  if ((next[0xA] += 4) == 0x10) {
    g_battle_work[2]++;
  }
}
