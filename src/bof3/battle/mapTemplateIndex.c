#include "bof3/battle/battle03_internal.h"

/* @source 0x801DD7AC
 * @behavior returns one indexed state byte, mapping value seven to zero.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 mapTemplateIndex(s32 arg0) {
  u8 var = fieldRecordIndexTable[arg0 & 0xFF];

  if ((var & 0xFF) == 7) {
    var = 0;
  }
  return var;
}
