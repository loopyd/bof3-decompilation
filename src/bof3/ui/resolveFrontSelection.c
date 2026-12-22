#include "bof3/ui/game00_internal.h"

/* @behavior copies the active front selection/context into the shared cells
 *           selectionContextSeedState (seed), selectionContextXState and selectionContextYState (the two 16.16 context
 *           words) and selectionContextKindState (kind), refreshes the pending request kind for
 *           that seed through refreshPendingRequestKind, resolves the request through
 *           selectFlaggedRowValue with the context words taken as whole units and the
 *           stored seed, then sets the front-end phase byte D_80143BB0 to 5.
 * @source 0x8019FA28
 * @status exact
 * @match 100.00
 * @residual none
 */
void resolveFrontSelection(u16 selection_seed, u32 context_a, u32 context_b,
                   u8 context_kind) {
  selectionContextSeedState = selection_seed;
  selectionContextXState = context_a;
  selectionContextYState = context_b;
  selectionContextKindState = context_kind;
  refreshPendingRequestKind();
  selectFlaggedRowValue((s32)context_a >> 16, (s32)context_b >> 16, selectionContextSeedState);
  D_80143BB0 = 5;
}
