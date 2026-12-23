#include "bof3/context.h"
#include "bof3/core/slus_internal.h"

extern volatile u32 loaderTransferBaseState;
extern volatile u8  emiLoaderMode; /* @source 0x8014648A @kind bss */
extern volatile u32 emiCdSyncResult; /* @source 0x8014648C @kind bss */
extern volatile u8  streamSlotStateTable[];
extern volatile u8  loaderSetupState;
extern u16          loaderSlotSentinelState;

/* @behavior initializes the EMI/CD bootstrap state before the first active entry
 * is installed.
 * @source 0x80161F58
 * @status exact
 * @match 100.00
 * @residual none
 */
void initEmiLoader(void) {
  s32           i;
  u8*           slot_state;
  u32           bootstrap_address;
  u8            empty_state;
  volatile u32* loader_state;

  while (func_801753EC() == 0) {
  }

  VSync(3);

  bootstrap_address = 0x800E4800;
  empty_state = 0xff;
  i = 0x17;
  loader_state = &loaderTransferBaseState;
  slot_state = (u8*)loader_state + 0x53;

  *loader_state = bootstrap_address;
  loaderSetupState = 0;
  emiLoaderMode = 0;
  emiCdSyncResult = 0;
  loaderSlotSentinelState = 0xffff;

  do {
    *slot_state = empty_state;
    i -= 1;
    slot_state -= 1;
  } while (i >= 0);
}
