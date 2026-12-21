#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell at 0x1F800044, bound by this target's
 * map as g_battle_work. The original re-reads the cell with a fresh lui / lw
 * pair after every call and after the record copy because the stores made
 * through the loaded pointer may alias the cell. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle work record pointer in main RAM outside this overlay image,
 * bound by the generated undefined-symbol map. Byte 8 and words 0x34, 0x38 and
 * 0x3C are copied into the work object. */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */

/* Phase table of this overlay at 0x801EFC50, four words (0x200, 0xE00, 0xA00,
 * 0x600), selected by work byte 8. The original reaches it through its own
 * base symbol plus the scaled index. */
extern u32 D_801EFC50[]; /* @source 0x801EFC50 @kind data */

/* Shared main-RAM halfword at 0x801463C0, tested against 0xDF to choose the
 * direction byte the step stores. */
extern u16 battleKindState; /* @source 0x801463C0 @kind unknown */

/* Scratchpad word cell at 0x1F800004. The body takes its address once and
 * keeps that pointer across the sampler call, storing the phase into the cell
 * and reloading it for the second sampler. */
extern s32 scratchpadAngleState; /* @source 0x1F800004 @kind data */

/* Shared main-executable helper at 0x800AF764, called with no arguments after
 * the record triplet is copied into the work object. */
extern void updateBattleWorkPass(void); /* @source 0x800AF764 */

/* Overlay-family angular samplers at 0x801782FC and 0x801783C8: each takes a
 * twelve-bit phase and answers one axis sample in the fixed-point scale this
 * body multiplies by 0x48 and shifts right twelve. */
extern s32 mathSineFixed(s32 angle); /* @source 0x801782FC @kind function */
extern s32 mathCosineFixed(s32 angle); /* @source 0x801783C8 @kind function */

/* @source 0x801EF47C
 * @behavior Work-byte-2 step handler, entry 0 of the three-entry code-pointer
 *           run at 0x801EFC44 that the handler at 0x801EF404 calls through
 *           work byte 2, so no jal in the payload names this span. It first
 *           decrements work byte 9 modulo 256 and returns at once while the
 *           incremented value is still nonzero. On zero it copies the shared
 *           battle record reached through 0x801EB4E0 into the work object at
 *           0x1F800044: work byte 8 takes record byte 8 and work words 0x34,
 *           0x38 and 0x3C take the record words at the same offsets, with both
 *           cells re-read between the byte group and the word group. It then
 *           calls the main-executable helper 0x800AF764 with no arguments.
 *           Next it forms a twelve-bit phase from work byte 0x0B: the low three
 *           bits of that byte shifted left 8 are stored in the scratchpad cell
 *           0x1F800004 and the same value plus 0x400 plus the word of the table
 *           at 0x801EFC50 that work byte 8 selects is stored to the cell and
 *           passed to the sampler 0x801782FC. The sample times 0x48 shifted
 *           right twelve is added to work halfword 0x2E; the sampler 0x801783C8
 *           is called on the phase reloaded from 0x1F800004 and the like product
 *           is added to work halfword 0x30. Work word 0x14 then takes the table
 *           word selected by work byte 8. It sets work byte 0x0B to 0 when the
 *           shared halfword 0x801463C0 equals 0xDF and to 0x10 otherwise, then
 *           clears work byte 9 and work byte 0x0A through separate cell reads
 *           and increments work byte 2, advancing the handler table. The
 *           0x20-byte frame keeps $ra at 0x1C and $s0 at 0x18 across the calls.
 *           Takes no arguments and returns nothing. The role of the work
 *           position pair 0x2E/0x30 and of the phase table stay
 *           offset-anchored.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateSeedRecordMotion(void) {
  u8 *source;
  u8 *work;
  u8 *angleWork;
  u8 *spanWork;
  u8 *tailWork;
  s32 *cell;
  s32 angle;
  s32 sample;

  if (--g_battle_work[9] == 0) {
    g_battle_work[8] = battleCurrentLocalWork[8];
    source = battleCurrentLocalWork;
    work = g_battle_work;
    *(u32 *)(work + 0x34) = *(u32 *)(source + 0x34);
    *(u32 *)(work + 0x38) = *(u32 *)(source + 0x38);
    *(u32 *)(work + 0x3C) = *(u32 *)(source + 0x3C);
    updateBattleWorkPass();
    angleWork = g_battle_work;
    angle = (angleWork[0xB] & 7) << 8;
    cell = &scratchpadAngleState;
    *cell = angle;
    angle = angle + 0x400;
    angle = angle + D_801EFC50[angleWork[8]];
    *cell = angle;
    sample = mathSineFixed(*cell);
    spanWork = g_battle_work;
    *(u16 *)(spanWork + 0x2E) += (sample * 0x48) >> 12;
    sample = mathCosineFixed(*cell);
    tailWork = g_battle_work;
    *(u16 *)(tailWork + 0x30) += (sample * 0x48) >> 12;
    *(s32 *)(tailWork + 0x14) = D_801EFC50[tailWork[8]];
    if (battleKindState == 0xDF) {
      tailWork[0xB] = 0;
    } else {
      tailWork[0xB] = 0x10;
    }
    g_battle_work[9] = 0;
    g_battle_work[0xA] = 0;
    g_battle_work[2]++;
  }
}
