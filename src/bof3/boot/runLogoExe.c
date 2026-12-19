#include "bof3/core/slus_internal.h"

extern u32    logoExecEntryState;
extern u32    logoExecAuxState;
extern u_long bootReturnOrderingTable;

/* @behavior loads and transfers control to LOGO.EXE, then restores the boot
 * rendering path after the loaded executable returns.
 * @source 0x8014AEE0
 * @status exact
 * @match 100.00
 * @residual none
 */
void runLogoExe(void) {
  u_long* ordering_table;
  u32*    exec_state;

  resourceLoadImageFile(logoExePathStrings);

  exec_state = &logoExecEntryState;
  *exec_state = 0x801FF000;
  logoExecAuxState = 0;

  StopCallback();
  PadStop();
  func_8017E0B4();
  EnterCriticalSection();
  Exec((struct EXEC*)(exec_state - 8), 0, 0);
  ExitCriticalSection();
  initBootDiscEvents();

  ordering_table = &bootReturnOrderingTable;
  ClearOTag(ordering_table, 8);
  DrawOTag(ordering_table);
  ordering_table += 0x24;
  ClearOTag(ordering_table, 8);
  DrawOTag(ordering_table);

  clearRenderRect(0, 0, 0x400, 0x200);
  DrawSync(0);
  SetDispMask(1);
}
