#include "bof3/ui/game00_internal.h"

/* @behavior Walks the D_80146254 work records, publishes each as the active work record and stores the routeIndexStepSign result for D_801478[D_801462EC] into record byte 0x0B.
 * @source 0x801BEDD0
 * @status exact
 * @match 100.00
 * @residual none
 */
void initializeWorkRouteSteps(void) {
  s32 i;

  for (i = 0; i < D_80146254; i++) {
    g_game_work = (struct GameWorkArea*)&partyWorkRecordTable[i * 0x140];
    g_game_work->field_0B = (u8)routeIndexStepSign(D_801CD478[D_801462EC]);
  }
}
