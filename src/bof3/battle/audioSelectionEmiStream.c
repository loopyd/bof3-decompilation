#include "bof3/battle/battle03_internal.h"

/* @source 0x801D7234
 * @behavior Once the EXE-side EMI loader reports ready, runs the front-end hook
 *           published at battleFrontendHookState and, while the D_80146325 bit-0x40 gate is
 *           clear, resets the current front-end selection effect through
 *           func_8015D5D8. A selection index other than 0xFF then stages the
 *           0x80181EB8 entry it selects into the EMI loader state record: the
 *           entry effect bytes go to loaderPrimaryEffectState/loaderSecondaryEffectState, the 0x20 transfer
 *           bit of emiLoaderState is raised (with the 0x40 bit as well while
 *           battleStateFlags carries bit 0x10), and the entry stream slot is
 *           published at streamSlotOrTimer and started through func_80161FDC. A 0xFF
 *           selection raises bit 0x08 of battleStateFlags instead. Every path that
 *           passes the loader gate advances the battle front-end state byte
 *           battleDispatchStep that dispatchStateTableAd20 uses to select
 *           entry 1 of the battlerSnapshotHandlers handler table, which is this handler.
 * @status exact
 * @match 100.00
 * @residual none
 */
void audioSelectionEmiStream(void) {
  volatile u8* state;
  u8 loaderState;
  u8 selection;
  u16 slot;
  u8 gate;
  u8 secondary;

  if (func_80162D00() != 0) {
    battleFrontendHookState();
    if ((D_80146325 & 0x40u) == 0u) {
      func_8015D5D8();
      selection = frontSelection;
      if (selection != 0xFFu) {
        loaderState = emiLoaderState;
        loaderPrimaryEffectState = D_80181EBA[selection * 4];
        secondary = ((u8 *)D_80181EBB)[selection * 4];
        emiLoaderState = loaderState | 0x20u;
        gate = battleStateFlags;
        loaderSecondaryEffectState = secondary;
        if ((gate & 0x10u) != 0u) {
          emiLoaderState = loaderState | 0x60u;
        }
        slot = audioSelectionRecordsTable[selection * 2];
        streamSlotOrTimer = slot;
        func_80161FDC(slot);
      } else {
        battleStateFlags |= 8u;
      }
    }
    state = &battleDispatchStep;
    *state += 1u;
  }
}
