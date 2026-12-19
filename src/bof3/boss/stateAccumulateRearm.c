#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell the battle code publishes the current
 * work record into. The original loads the cell into a register for the store
 * at work offset 0x2A and re-reads it for each of the byte stores that follow
 * the accumulation pass. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared main-program effect submitter at 0x8014D8D4; its answer is not read
 * here. */
u32 func_8014D8D4(u8 arg0); /* @source 0x8014D8D4 */

/* Shared main-program readiness helper at 0x8014DAEC; its answer is not read
 * here. */
void stepActiveWorkSequence(void); /* @source 0x8014DAEC */

/* Shared main-program enemy accumulation pass at 0x801E54EC: it raises the
 * scratch work flag 0x40 and leaves 2, 0, 0 in work bytes +1..+3. */
void func_801E54EC(void); /* @source 0x801E54EC */

/* @source 0x800C1CB0
 * @behavior Word 0x800C3230, entry 16 of this overlay handler run 0x800C31F0
 *           and entry 4 of the run 0x800C3220: submits effect id 0xF through
 *           the shared helper 0x8014D8D4, clears work byte 0x2A through the
 *           scratchpad work pointer cell 0x1F800044, runs the readiness helper
 *           0x8014DAEC and the accumulation pass 0x801E54EC, then overrides the
 *           re-arm state the pass leaves: it clears bit 0x40 of work byte 0 and
 *           writes 3, 0, 0 into work bytes 1, 2 and 3. The pointer-cell load
 *           sits before the store at 0x2A and the store fills the delay slot of
 *           the 0x8014DAEC call; the cell is reloaded for each of the four byte
 *           updates after the pass. The 0x18-byte frame only keeps $ra at 0x10
 *           across the calls. It takes no arguments and returns nothing. Same
 *           handler shape as the exact sibling 0x800C2074 of this overlay,
 *           whose only difference is the effect id 0xD it passes, and of the
 *           exact sibling 0x800C1938 of BIN/BOSS/BOSS022.EMI#13, which adds a
 *           record flag store before the re-arm bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAccumulateRearm(void) {
  u8 *work;

  func_8014D8D4(0xFu);
  work = g_battle_work;
  work[0x2A] = 0;
  stepActiveWorkSequence();
  func_801E54EC();
  g_battle_work[0] &= 0xBFu;
  g_battle_work[1] = 3;
  g_battle_work[2] = 0;
  g_battle_work[3] = 0;
}
