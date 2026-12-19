#include "bof3/ui/shop00_internal.h"

/* @source 0x801E2BC4
 * @behavior forwards the panel task's x and field-6 halfwords, the u16 entry of
 *           the taskBorderWidthTable table selected by task byte 0xA, the constant 0x34,
 *           task byte 0xB and the constant 6 to emitLineRectangleBorder.
 * @status exact
 * @match 100.00
 * @residual none
 */
void emitTaskBorderRect(void) {
  PanelTask* task;
  u32 index;

  task = panelTaskRoot;
  index = *((u8*)task + 0xA);
  emitLineRectangleBorder(task->x, task->field_06, taskBorderWidthTable[index], 0x34,
                *((u8*)task + 0xB), 6);
}
