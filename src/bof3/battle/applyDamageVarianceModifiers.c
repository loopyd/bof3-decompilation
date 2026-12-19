#include "bof3/battle/battle03_internal.h"

extern int rand(void);
/* @behavior applies the current scratchpad damage modifiers, variance table, and
 * optional battler-specific scale table to one signed damage value.
 * @source 0x801DCD50
 * @status exact
 * @match 100.00
 * @residual none
 */
u32 applyDamageVarianceModifiers(u32 arg0, u8 arg1, s32 arg2) {
  volatile u16 *scratch;
  s32 scaled;
  s32 scale;
  s32 value;

  u16 flags;
  s32 mode;

  value = arg2 << 8;
  scaled = value;
  scale = (0x100 - ((scaled / 0x3e800) * 0x20000)) >> 8;
  if (scale < 0xcd) {
    scale = 0xcd;
  }

  value = (((scaled * scale) >> 8) * damageVarianceScales[rand() & 7]) >> 8;

  scratch = &scratchpadTypeFlagsTable;
  flags = scratch[0];
  mode = flags & 0x1f;
  if (mode != 0) {
    value = (value * (s16)mathSumElementResistance(arg1, flags)) / 100; /* @source 0x800A2AE0 @kind data */
  }
  if ((scratch[0] & 0x20) != 0) {
    if (arg1 < 3) {
      value = (value * damagePercentages[partyWorkRecordTable[arg1].unk_a4]) / 100;
    } else {
      value = (value * damagePercentages[enemyReserveRecordsTable[arg1 - 3].unk_b4]) / 100;
    }
  }

  if ((value & 0xff) >= 0x80) {
    value += 0x100;
  }
  return (u32)((value << 8) >> 16);
}
