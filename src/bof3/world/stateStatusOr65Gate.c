#include "bof3/bof3.h"

extern s8 areaMode; /* @source 0x801490C7 @kind unknown */
extern u16 areaStatusCode; /* @source 0x801490A8 @kind unknown */
extern u8 g_ScenarioProgress;

/* @source 0x801F2CB8
 * @behavior Loads the shared gate byte areaMode with a signed byte read
 *           (`lb`, so the cell is s8), stores 0xFFFF into the shared status
 *           halfword areaStatusCode (`ori v0,0,0xFFFF`, `sh`), then stores 0x64
 *           into the shared scenario progress byte g_ScenarioProgress when the
 *           gate byte reads 0 and 0x65 when it reads 1; any other gate value
 *           leaves that byte untouched. Each arm's constant is materialised in
 *           $v0 and fills the branch delay slot of the test that selects it, and
 *           the two arm stores share one store site at the join. Takes no
 *           arguments, calls nothing, returns nothing; leaf with no frame.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStatusOr65Gate(
    void) {
  s32 gate;

  gate = areaMode;
  areaStatusCode = 0xFFFF;
  switch (gate) {
  case 0:
    g_ScenarioProgress = 0x64;
    break;
  case 1:
    g_ScenarioProgress = 0x65;
    break;
  default:
    break;
  }
}
