#include "bof3/bof3.h"

/* Scratchpad work-object pointer cell the battle code publishes the current
 * work record into. The original loads the cell into a register for the store
 * at work offset 0x2A and re-reads it for each of the byte stores that follow
 * the accumulation pass. */
extern u8 *g_battle_work; /* @source 0x1F800044 @kind data */

/* Shared battle mode byte the main program publishes at 0x801462EA; the exact
 * sibling publishDataBattlerFields tests it against 0x1A and this handler
 * against 0x19. */
extern u8 battleModeState; /* @source 0x801462EA @kind data */

/* Shared byte the main program latches to 2 before starting the front-end
 * action 0x20 on the battle-mode-0x19 arm; the exact sibling
 * publishBattleHooksBackup publishes the hook trio of this overlay. */
extern u8 D_8014864C; /* @source 0x8014864C @kind data */

/* Shared main-program effect submitter at 0x8014D8D4; its answer is not read
 * here. */
u32 func_8014D8D4(u8 arg0); /* @source 0x8014D8D4 */

/* Shared main-program readiness helper at 0x8014DAEC; its answer is not read
 * here. */
void stepActiveWorkSequence(void); /* @source 0x8014DAEC */

/* Shared main-program enemy accumulation pass at 0x801E54EC: it raises the
 * scratch work flag 0x40 and leaves 2, 0, 0 in work bytes +1..+3. */
void func_801E54EC(void); /* @source 0x801E54EC */

/* Shared main-program front-end action helper at 0x80150224. */
void startFrontendAction(s32 action); /* @source 0x80150224 */

/* @source 0x800C19C0
 * @behavior Entry 4 of this overlay handler run 0x800C31CC: submits effect id
 *           0xF through the shared helper 0x8014D8D4, clears work byte 0x2A
 *           through the scratchpad work pointer cell 0x1F800044, runs the
 *           readiness helper 0x8014DAEC and the accumulation pass 0x801E54EC,
 *           then overrides the re-arm state the pass leaves: it clears bit 0x40
 *           of work byte 0 and writes 3, 0, 0 into work bytes 1, 2 and 3. When
 *           the shared battle mode byte 0x801462EA reads 0x19 it also latches 2
 *           into 0x8014864C and starts front-end action 0x20 through
 *           startFrontendAction. The pointer-cell load sits before the store at 0x2A
 *           and the store fills the delay slot of the 0x8014DAEC call; the cell
 *           is reloaded for each of the four byte updates after the pass. The
 *           0x18-byte frame only keeps $ra at 0x10 across the calls. It takes no
 *           arguments and returns nothing. The only in-image word naming this
 *           address is 0x800C31DC, word 4 of the same run. Same handler shape
 *           as the exact siblings 0x800C1CB0 and 0x800C2074 of this overlay,
 *           which carry the same body without this front-end action tail and
 *           pass effect ids 0xF and 0xD.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateAccumulateFrontAction(void) {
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
  if (battleModeState == 0x19u) {
    D_8014864C = 2;
    startFrontendAction(0x20);
  }
}
