#include "bof3/battle/battle15_internal.h"

/* Each row starts at record +0x08. The stat routines read the first
 * eight entries as signed modifiers and scale each stat by 100 plus
 * twice its modifier. The original addresses the two runs separately. */
extern u8 partyStatModifiers[][0x140]; /* @source 0x80145FBC @kind table */
extern u8 enemyStatModifiers[][0x118]; /* @source 0x801EB738 @kind table */

/**
 * @source 0x800A17A4
 * @behavior Runs selection pass stateRefreshFlagStatus, then clears the selected
 *   battler's record state. For a selected byte below three the record is the
 *   0x140-stride party record above 0x80145FB8, otherwise the 0x118-stride
 *   reserve record above 0x801EB734 at index minus three. It zeroes the eight
 *   stat modifiers at record +0x08, clears bits 0x8000 and 0x10000 of the word at
 *   +0x00, and clears bits 0x40, 0x80, 0x100, 0x200, 0x800, 0x1000, 0x2000 and
 *   0x40000 of the word at +0x04; every index use re-reads the selected byte
 *   damageTargetIndexState. It then calls func_800A9BD8 with the selected byte. Other selection
 *   handlers set these flags.
 * @status exact
 * @match 100.00
 * @residual none
 */
void runSelectionClearState(void)
{
  /* The cleared-run index is read through a pointer so the original's
   * register-held address reproduces; the cell is volatile so each use
   * reloads it after the record stores in between. */
  volatile u8 *sel;
  /* Reserve-record row index: the byte minus three, kept in a local so the
   * 0x118 scale is applied to the subtracted value rather than folded into
   * the store displacement. */
  u32 offset;
  /* Clear mask of the word being cleared; a local keeps the original's
   * pointer/mask register pair. */
  u32 clearMask;
  u8 i;

  stateRefreshFlagStatus();
  if (((u8 *)&damageTargetIndexState)[0] < 3) {
    i = 0;
    do {
      partyStatModifiers[((u8 *)&damageTargetIndexState)[0]][i] = 0;
      i++;
    } while (i < 8);
    sel = &damageTargetIndexState;
    clearMask = 0xFFFE7FFF;
    battlerGuardFlagTable[sel[0]].unk_00 &= clearMask;
    clearMask = 0xFFFBC43F;
    battlerFlagRecords[sel[0]].flags_00 &= clearMask;
  } else {
    i = 0;
    do {
      offset = ((u8 *)&damageTargetIndexState)[0] - 3;
      enemyStatModifiers[offset][i] = 0;
      i++;
    } while (i < 8);
    sel = &damageTargetIndexState;
    clearMask = 0xFFFE7FFF;
    enemyGuardFlagsTable[sel[0] - 3].unk_00 &= clearMask;
    clearMask = 0xFFFBC43F;
    enemyStatusFlagsTable[sel[0] - 3].word_00 &= clearMask;
  }
  func_800A9BD8(sel[0]);
}
