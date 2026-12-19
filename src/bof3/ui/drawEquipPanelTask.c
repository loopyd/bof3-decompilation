#include "bof3/ui/shop00_internal.h"

/* Both the mode byte and the scaled record offset are byte-required locals:
 * computing them inline lets gcc reserve two extra frame words for the record
 * address, and the u8 local is what keeps the mode mask scheduled after the
 * first call. */
/* @source 0x801DB938
 * @behavior shop panel emitter: submits the shaded panel rectangle through
 *           drawFramedTexturedPanel with the task's x and field-6 halfwords, the fixed
 *           0x8B by 0x9F size, the low byte of arg1 offset by 0xF0 and the
 *           main-RAM CLUT-bank byte clutBank as the trailing stack argument,
 *           then draws the same task twice, once through the equipment-slot
 *           block renderEquipSlotRows and once through the
 *           still-unlifted shop row emitter func_801D9254, with the leading
 *           byte of the 0x140-byte-stride record characterIndexTable selected by task
 *           byte 0xC and the low byte of arg1.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawEquipPanelTask(PanelTask* task, u32 arg1) {
  u32 off;
  u8 mode = arg1 & 0xFF;

  drawFramedTexturedPanel(task->x, task->field_06, 0x8B, 0x9F, (arg1 + 0xF0) & 0xFF,
                clutBank);
  off = *((u8*)task + 0xC) * 0x140;
  renderEquipSlotRows(task->x, task->field_06, characterIndexTable[off],
                                   mode);
  off = *((u8*)task + 0xC) * 0x140;
  func_801D9254(task->x, task->field_06, characterIndexTable[off], mode);
}
