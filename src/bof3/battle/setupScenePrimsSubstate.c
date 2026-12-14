#include "bof3/bof3.h"

/* frontModeGate gates the scene and D_801462E3 selects the substate.
 * The panel starts at X = 0x2C. The palette handler advances it by four
 * before passing it to renderSlidingPanelGradient. */
extern u16 frontModeGate; /* @source 0x80143C40 @kind unknown */
extern u8 D_801462E3;  /* @source 0x801462E3 @kind unknown */
extern u16 slidingPanelX; /* @source 0x801463B0 @kind unknown */

void renderFullscreenColorTile(void);
void emitTintedPanelBorder(u8 color);

/* @source 0x801EEEB8
 * @behavior Rebuilds the battle scene draw environment and its 0x80 sprite
 *           through this target's two setup routines, then, while the shared
 *           scene gate frontModeGate stays clear, publishes 0x2C to the battle
 *           halfword slidingPanelX and advances the overlay dispatch substate
 *           byte D_801462E3.
 * @status exact
 * @match 100.00
 * @residual none
 */
void setupScenePrimsSubstate(void) {
  u8 substate;

  renderFullscreenColorTile();
  emitTintedPanelBorder(0x80);
  if (frontModeGate == 0) {
    substate = D_801462E3;
    slidingPanelX = 0x2C;
    D_801462E3 = substate + 1;
  }
}
