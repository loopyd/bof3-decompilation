#include "bof3/battle/battle03_internal.h"

/* @behavior submits one effect id selected from the current local work's halfword
 * at `0x2c` and the caller's byte index.
 * @source 0x801DD858
 * @status exact
 * @match 100.00
 * @residual none
 */
void submitCurrentWorkEffect(u32 arg0) {
  u32 masked = arg0 & 0xffu;
  const volatile u16* table = workEffectIds;
  u32 index = masked * 3u;
  queueFrontendCue((&table[index])[BATTLE_LOCAL_HALF_2C(BATTLE_LOCAL_WORK_PTR)]);
}
