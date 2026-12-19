#include "bof3/battle/battle15_internal.h"

/* Plain byte view of the volatile selection cell at 0x80146374: the original
 * materializes that cell's address once and reads the plain byte through it
 * both before and after the flag store. */
typedef struct BattleSelectionCell {
  u8 index;
} BattleSelectionCell;

/**
 * @source 0x800A15DC
 * @behavior Runs selection pass stateRefreshFlagStatus, raises flag 0x80 in the flag
 *   word of the selected record - the 0x140-stride party record at 0x80145FB8
 *   for indices below three, the 0x118-stride reserve record at 0x801EB734 at
 *   index minus three otherwise - then reloads the selection and advances that
 *   record's byte at +0x11, which stops at 2. That byte is the damage
 *   multiplier counter applyPendingBattleDamage reads at record + 0x11.
 * @status exact
 * @match 100.00
 * @residual none
 */
void advanceDamageMultiplier(void)
{
  u32 index;
  u32 current;
  u32 offset;
  BattleSelectionCell *selected;
  u8 advance;

  stateRefreshFlagStatus();
  selected = (BattleSelectionCell *)&actingBattlerWorkIndex;
  index = selected->index;
  if (index < 3) {
    battlerFlagRecords[index].flags_00 |= 0x80;
    current = selected->index;
    offset = current * 0x140;
    advance = partyDamageMultiplierState[offset];
    if (advance < 2) {
      partyDamageMultiplierState[offset] = (u8)(advance + 1);
    }
  } else {
    enemyStatusFlagsTable[index - 3].word_00 |= 0x80;
    current = selected->index;
    offset = (current - 3) * 0x118;
    advance = damageMultiplierCountTable[offset];
    if (advance < 2) {
      damageMultiplierCountTable[offset] = (u8)(advance + 1);
    }
  }
}
