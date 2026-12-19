#include "bof3/ui/game00_internal.h"

/**
 * @source 0x801C39D8
 * @behavior Dispatches to one of two helpers, forwarding the low bytes of the
 * fourth and fifth arguments.
 * @status exact
 * @match 100
 * @residual none
 */
u8 dispatchAlternateQuery(s32 arg0, s32 arg1, s32 use_alt, u8 arg3, u8 arg4)
{
  u8 result;

  if (use_alt != 0) {
    result = queryTileBoundaryUniform(arg0, arg1, arg3, arg4);
  } else {
    result = queryTileForwardUniform(arg0, arg1, arg3, arg4);
  }
  return result;
}
