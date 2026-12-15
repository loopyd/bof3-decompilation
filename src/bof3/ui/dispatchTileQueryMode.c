#include "bof3/ui/game00_internal.h"

/**
 * @source 0x801C472C
 * @behavior Dispatches a four-argument tile query by mode.
 * @status exact
 * @match 100
 * @residual none
 */
u8 dispatchTileQueryMode(s32 arg0, s32 arg1, s32 mode, u8 value, u8 option)
{
  if (mode == 0) {
    return queryForwardTileCodes(arg0, arg1, value, option);
  }
  return queryBoundaryTileCodes(arg0, arg1, value, option);
}
