#include "bof3/core/slus_internal.h"

/* @behavior Initializes the runtime work buffers and subsystem state used by
 * the executable's boot loop.
 * @source 0x8014ACA0
 * @status exact
 * @match 100.00
 * @residual none
 */
void initBootRuntime(void) {
  u8* work;

  initBootDiscEvents();
  initBootDisplayEnvs();
  work = bootWorkBufferTable;
  clearBootOtEntry(work);
  clearBootOtEntry(work + 0x90);
  initCallbackSlots();
  framePageIndexState = 0;
  activeBootBufferState = work;
  clearRenderRect(0, 0, 0x400, 0x200);
  DrawSync(0);
  SetDispMask(1);
  rebuildBootRenderTables();
}
