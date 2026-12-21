#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map as g_battle_work. The original re-reads the cell with a fresh lui / lw
 * pair after every call and before the byte-9 test because the stores made
 * through the loaded pointer may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer in main RAM outside this overlay image,
 * bound by the generated undefined-symbol map. Only byte 0x0B is decremented
 * here, immediately before the work head is cleared. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Overlay-family angular samplers at 0x801782FC and 0x801783C8: each takes the
 * twelve-bit phase held in work word 0x14 and answers one axis sample in the
 * fixed-point scale this body multiplies by 0x18 and shifts right twelve. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC @kind function */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 @kind function */

/* This overlay's work-head clear at 0x801EFBDC, lifted exact as
 * stateClearWorkHead: it clears work bytes 0x00 through 0x04 through the
 * scratchpad pointer cell. */
extern void stateClearWorkHead(void); /* @source 0x801EFBDC */

/* @source 0x801EF6E0
 * @behavior Work-byte-2 step handler, entry 2 of the three-entry code-pointer
 *           run at 0x801EFC44 that the handler at 0x801EF404 calls through
 *           work byte 2, so no jal in the payload names this span. It reads the
 *           work object at 0x1F800044, passes work word 0x14 to the sampler
 *           0x801782FC and adds that sample times 0x18 shifted right 12 to work
 *           halfword 0x2E. It then passes the same work word 0x14 to the paired
 *           sampler 0x801783C8, increments work byte 9 modulo 256, and adds the
 *           second sample times 0x18 shifted right 12 to work halfword 0x30.
 *           When work byte 9 equals 0x14 it decrements byte 0x0B of the shared
 *           battle work record reached through 0x801EB4E0 and calls this
 *           overlay's work-head clear at 0x801EFBDC. The 0x18-byte frame keeps
 *           only $ra at 0x10 across the calls. Takes no arguments and returns
 *           nothing. The roles of the work position pair 0x2E/0x30 and of work
 *           bytes 9 and 2 stay offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateFinishSampledMotion(void) {
  u8 *work;
  u8 *work2;
  u8 *next;
  s32 sample;

  sample = mathSineFixed(*(s32 *)(g_battle_work + 0x14));
  work = g_battle_work;
  *(u16 *)(work + 0x2E) += (sample * 0x18) >> 12;
  sample = mathCosineFixed(*(s32 *)(work + 0x14));
  work2 = g_battle_work;
  work2[9]++;
  next = g_battle_work;
  *(u16 *)(work2 + 0x30) += (sample * 0x18) >> 12;
  if (next[9] == 0x14) {
    battleCurrentLocalWork[0xB]--;
    stateClearWorkHead();
  }
}
