#include "bof3/scenario/scena16_internal.h"

/* Shared front selector/context setter at 0x8019FA28: seeds a front
 * selector context with a selection seed, two context words and a kind.
 * @source 0x8019FA28 @kind function */
extern void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                          u8 context_kind);

extern u16 frontSeedState; /* @source 0x801448FC */
extern u8  frontKindState; /* @source 0x801448FF */
extern u32 frontContextAState; /* @source 0x80144900 */
extern u32 frontContextBState; /* @source 0x80144904 */
extern s8  D_80146872;
extern u8  D_8014832E;

/* @behavior boots the primary SCENA16 state and waits for slot 6 to finish.
 * @source 0x801F6CCC
 * @status exact
 * @match 100.00
 * @residual none
 */
void bootRouteSelection(void) {
  dispatchSceneHandler(0u);
  D_8014832E = 0x1fu;
  resolveFrontSelection(4u, 0x1a0000u, 0x88000u, 5u);
  frontSeedState = 4u;
  frontContextAState = 0x1a0000u;
  D_80146258 |= 0x240u;
  frontContextBState = 0x88000u;
  frontKindState = 5u;
  func_80161BBC(6u);

  while (!func_80162D00()) {
    yieldCallbackSlotScheduler(1u);
  }

  g_ScenarioProgress = 0u;
  D_80146872 = 1;
}
