#include "bof3/core/slus_internal.h"

/* @behavior Adds a delta to a byte field that saturates at 100. A field that
 * already reads 100 is left alone and reports no change. Otherwise the sum is
 * stored truncated to a byte, a negative stored byte is cleared, and a stored
 * byte above 100 is capped. Returns 1 when the field was updated and 0 when the
 * field already sat at the cap. The delta is not sign-shaped: both directions
 * clamp through the stored byte.
 * @source 0x80165694
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 addDeltaWith100Cap(volatile u8* target, s32 value) {
  u8 current;

  current = *target;
  if ((current & 0xFF) == 100) {
    return 0;
  }
  *target = (u8)(current + (u32)value);
  if ((s8)(current + (u32)value) < 0) {
    *target = 0;
  }
  if (*target < 101) {
    return 1;
  }
  *target = 100;
  return 1;
}
