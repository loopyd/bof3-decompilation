#include "bof3/bof3.h"

extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */
extern u8 *battleCurrentLocalWork; /* @source 0x801EB4E0 @kind unknown */
extern u32 D_801EF9D0[]; /* @source 0x801EF9D0 @kind table */
extern u32 D_801EF9D4[]; /* @source 0x801EF9D4 @kind table */
extern u32 D_801EF9D8[]; /* @source 0x801EF9D8 @kind table */
extern void func_801DD350(u8 *work); /* @source 0x801DD350 @kind function */
extern void updateBattleWorkPass(void); /* @source 0x800AF764 @kind function */

/* @source 0x801EF3B8
 * @behavior Per-frame work step of this overlay: entry 4 of the seven-word
 *           handler run at 0x801EF9B4 and entry 3 of the substep run at
 *           0x801EF9B8, which callWorkStepTable and callSubstepHandler index
 *           with work bytes 1 and 2. It first decrements work byte 0x09 and
 *           returns while that countdown is nonzero. On zero it copies the
 *           shared battle record reached through the pointer cell at
 *           0x801EB4E0 into the work object: byte 0x08 and words 0x34, 0x38
 *           and 0x3C, each cell read separate from the byte copy. It then
 *           indexes the twelve-byte-stride step triplet table at 0x801EF9D0
 *           with work byte 0x0B, storing the first signed word into work word
 *           0x0C and the second into work word 0x10, and calls the shared
 *           helper at 0x801DD350 with the work pointer. After the call it
 *           reloads the work object, adds work word 0x0C to word 0x34 and
 *           word 0x10 to word 0x38, adds the third triplet word at
 *           0x801EF9D8 to work word 0x3C, and calls the shared helper at
 *           0x800AF764. It then clears work bytes 0x09 and 0x0A through
 *           separate cell reads and increments work byte 0x02 so the
 *           dispatcher advances. Takes no arguments, returns nothing and reads
 *           or writes no other state; the 0x18-byte frame keeps $ra at 0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateApplyMotionTriplet(void) {
  u8 *work;
  u8 *record;
  u8 *position;

  if (--g_battle_work[9] == 0) {
    g_battle_work[8] = battleCurrentLocalWork[8];
    work = g_battle_work;
    record = battleCurrentLocalWork;
    *(u32 *)(work + 0x34) = *(u32 *)(record + 0x34);
    *(u32 *)(work + 0x38) = *(u32 *)(record + 0x38);
    *(u32 *)(work + 0x3C) = *(u32 *)(record + 0x3C);
    *(u32 *)(work + 0xC) = D_801EF9D0[work[0xB] * 3];
    *(u32 *)(work + 0x10) = D_801EF9D4[work[0xB] * 3];
    func_801DD350(work);
    position = g_battle_work;
    *(u32 *)(position + 0x34) += *(u32 *)(position + 0xC);
    *(u32 *)(position + 0x38) += *(u32 *)(position + 0x10);
    *(u32 *)(position + 0x3C) += D_801EF9D8[position[0xB] * 3];
    updateBattleWorkPass();
    g_battle_work[9] = 0;
    g_battle_work[0xA] = 0;
    g_battle_work[2]++;
  }
}
