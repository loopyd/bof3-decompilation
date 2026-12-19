#include "bof3/ui/shop00_internal.h"

/* The record walk advances the table byte clutBank by the 0xA4 record size
 * and reads the three record bytes as fixed displacements from it, so the walk
 * carries a single induction register and the stride add lands in the
 * loop-back delay slot. */
/* @source 0x801E4E9C
 * @behavior shop panel emitter reached from the panel state dispatcher
 *           dispatchFieldIconState, which forwards the global panel task root: emits the
 *           panel backing through drawFramedTexturedPanel with the task's x/field-6
 *           halfwords offset by 3, the constants 0x72 and 0x58, the constant 0
 *           and the main-RAM CLUT-bank byte clutBank. It then walks the eight
 *           0xA4-byte-stride field records at clutBank + 0x1B, and for every
 *           record whose byte at +2 has bit 0 set and whose byte at +0x16
 *           matches the main-RAM byte selectedFieldRecordState it emits the record through
 *           emitShopFieldIcon at the task's x/field-6 coordinates
 *           plus a running
 *           (x, y) icon offset (record byte at +0 as the third argument).
 *           The x offset steps by 0x25 and wraps to 0 with the y offset
 *           stepping by 0x2A once it reaches 0x4B. Finally it draws the panel
 *           frame through renderPanelFrame with the task's x/field-6 halfwords and
 *           the constants 0xD and 0xA. The walk base is the documented
 *           0xA4-byte record table at 0x80144968 plus 7, so the bytes read at
 *           +0x1B, +0x1D and +0x31 are record offsets +7, +9 and +0x1D.
 * @status exact
 * @match 100.00
 * @residual none
 */
void drawFieldGridPanel(PanelTask* task) {
  u8* bank;
  s16 x;
  s32 y;
  u8 i;

  bank = &clutBank;
  drawFramedTexturedPanel(task->x + 3, task->field_06 + 3, 0x72, 0x58, 0, *bank);
  x = 0;
  y = 0;
  for (i = 0; i < 8; i++) {
    if ((bank[0x1B + 2] & 1) != 0 && bank[0x1B + 0x16] == selectedFieldRecordState) {
      emitShopFieldIcon(task->x + x + 4, task->field_06 + y + 5,
                                    bank[0x1B], 0);
      x = x + 0x25;
      if (x >= 0x4B) {
        x = 0;
        y = y + 0x2A;
      }
    }
    bank += 0xA4;
  }
  renderPanelFrame(task->x, task->field_06, 0xD, 0xA);
}
