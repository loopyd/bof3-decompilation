#include "bof3/battle/battle03_internal.h"

/* @behavior submits one enemy battler script block through the common helper rooted
 * at `0x801490d8`.
 * @source 0x801DEA18
 * @status exact
 * @match 100.00
 * @residual none
 */
void submitEnemyScriptBlock(u32 arg0) {
  s32 shift;
  void* data;

  arg0 &= 0xff;
  shift = 2;
  data = itemNameStrings;
  copyBoundedString(data,
                 (u32)(battlerScriptFields + (((((arg0 << 3) + arg0) << shift) - arg0)
                                      << 3)),
                 8u);
}
