#include "bof3/ui/commu00_internal.h"
#include <stdlib.h>

/* @source 0x801F0BF4
 * @behavior activates a task slot and assigns it a small randomized label
 * @status exact
 * @match 100.00
 * @residual none
 */
void activateTaskRandomLabel(u8 task_index) {
  u8 value;
  u8 narrow_task_index;
  u32 offset;

  narrow_task_index = task_index & 0xFF;
  value = rand() & 7;
  if (value >= 5) {
    value -= 4;
  }

  offset = narrow_task_index * 0x98;
  ownerScanRecordTable[offset] = 1;
  taskLabelCodes[offset / 2] = value + 0xC2;
}
