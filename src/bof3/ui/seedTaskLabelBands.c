#include "bof3/ui/commu00_internal.h"
#include <stdlib.h>

/* @source 0x801F03D0
 * @behavior Clears taskLabelBandTable and fills three rows with three unique
 * random task-label values per row, using the effective u8 slotChanceTable
 * bounds at entries 4..6 and excluding values 159 and 160.
 * @status exact
 * @match 100.00
 * @residual none
 */
void seedTaskLabelBands(void) {
  s8 limits[3];
  s8* src;
  s32 band;
  s32 slot;
  s32 value;
  s32 index;
  u16 candidate;
  u8* limit_base;

  src = &slotChanceTable[4];
  __builtin_memcpy(limits, src, sizeof(limits));

  for (band = 0; band < 3; band++) {
    for (slot = 2; slot >= 0; slot--) {
      taskLabelBandTable[band][slot] = 0;
    }
  }

  band = 0;
  limit_base = (u8*)limits;
  for (; band < 3; band++) {
    slot = 0;
    while (slot < 3) {
      value = rand() & 0x1F;
      while (1) {
        if (limit_base[band] >= (u8)value) {
          break;
        }
        value -= rand() & 0xF;
      }
      candidate = (u16)((u8)value + 155);
      for (index = 0; index < 3; index++) {
        if (candidate == taskLabelBandTable[band][index]) {
          break;
        }
      }
      if ((u16)(candidate - 159) < 2) {
        continue;
      }
      if (index < 3) {
        continue;
      }
      taskLabelBandTable[band][slot] = candidate;
      slot++;
    }
  }
}
