#include "bof3/ui/game00_internal.h"

extern volatile u16 frontMainState;
extern volatile u16 D_80143F00;
extern volatile u8  D_80143F1F;
/* @source 0x80143F49 @kind unknown */
extern volatile u8  scenarioSubstate;
extern volatile u8  D_80143F4B;
extern volatile u16 frontSeedState; /* @source 0x801448FC */
extern volatile u8  frontKindState; /* @source 0x801448FF */
extern volatile u32 frontContextAState; /* @source 0x80144900 */
extern volatile u32 frontContextBState; /* @source 0x80144904 */
extern volatile u32 D_80144FC0;
extern volatile u8  frontSelection;
extern volatile u8  D_80146256;
extern volatile u16 D_8014625A;
extern volatile u8  battleModeState; /* @source 0x801462EA */
extern volatile u8  D_80146325;
extern volatile u8  D_80146880;
extern volatile u8  D_80146881;
extern volatile u8  D_8014832E;
extern volatile u8  orderTableIndexState;

/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void        resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                          u8 context_kind);
extern void func_801C1400(u32 arg0);

/* @behavior resets front-state globals, then seeds the authored selection byte from
 * the active EXE-side selection when one already exists.
 * @source 0x801970EC
 * @status exact
 * @match 100.00
 * @residual none
 */
void resetSelectionState(void) {
  u16 selection_seed;
  u16 world_flags;
  u32 context_a;
  u32 context_b;
  u8  context_kind;

  D_8014832E = 0x1fu;
  orderTableIndexState = 6u;

  func_801C1400(0u);
  selection_seed = frontSeedState;
  D_80143F00 = 0xffffu;
  world_flags = D_8014625A;
  context_a = frontContextAState;
  context_b = frontContextBState;
  context_kind = frontKindState;
  D_80146256 = 0u;
  scenarioSubstate = 0u;
  mainHandlerIndexState = 0u;
  D_80143F4B = 0u;
  D_80146325 = 0u;
  battleModeState = 0u;
  D_80146880 = 0u;
  D_80146881 = 0u;
  D_8014625A = world_flags | 0x4040u;
  resolveFrontSelection(selection_seed, context_a, context_b, context_kind);

  if (D_80144FC0 != 0u) {
    D_80143F1F = frontSelection;
  }

  frontSelection = 0xffu;
  frontMainState = 1u;
}
