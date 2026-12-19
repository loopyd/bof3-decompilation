#include "bof3/ui/commu00_internal.h"

/**
 * @source 0x801F12C8
 * @behavior Copies the selected record-kind byte into the task-indexed UI record.
 * @status exact
 * @match 100.00
 * @residual none
 */
u8 copySelectedKindTask(Commu00TaskSlot *slot)
{
  u32 task_index;
  s32 stride;

  task_index = slot->variant_arg_1;
  stride = 8;
  taskRecordKindTable[(task_index * 24) - task_index] =
      localSlotFlagsTable[(fairyRecordKindTable[slot->source_index * stride] - 1) * stride];
  return 0;
}
