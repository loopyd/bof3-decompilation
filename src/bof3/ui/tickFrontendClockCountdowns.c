#include "bof3/ui/game00_internal.h"

/* @source 0x80198CAC
 * @behavior ticks the front-end clock bytes at D_80144FC0-D_80144FC3 unless
 * D_80143BB0 holds 9: D_80144FC3 wraps to zero when it reaches 30, then
 * D_80144FC2 wraps to zero when it reaches 60, then D_80144FC1 wraps to zero
 * when it reaches 60, then D_80144FC0 increments while it stays below 99 and
 * otherwise pins D_80144FC1 and D_80144FC2 to 59; the whole tick is skipped
 * while the low three bytes already read 63:3B:3B (99:59:59). It then counts
 * the two front-end countdown words at primaryCountdownHighState and secondaryCountdownHighState down by one
 * tick - primaryCountdownFrameState/secondaryCountdownFrameState reload 29 when they would fall below zero,
 * primaryCountdownLowerState/secondaryCountdownLowerState and primaryCountdownUpperState/secondaryCountdownUpperState reload 59 the same way, and
 * primaryCountdownHighState/secondaryCountdownHighState decrement while nonzero, otherwise primaryCountdownUpperState/
 * primaryCountdownLowerState and secondaryCountdownUpperState/secondaryCountdownLowerState are cleared - skipping a word that is
 * already zero.
 * @status exact
 * @match 100.00
 * @residual none
 */
void tickFrontendClockCountdowns(void) {
  u8* clock;

  if (D_80143BB0 == 9u) {
    return;
  }

  if ((*(u32 *)(void *)&D_80144FC0 & 0xFFFFFFu) != 0x3B3B63u) {
    if (++D_80144FC3 >= 0x1Eu) {
      D_80144FC3 = 0u;
      if (++D_80144FC2 >= 0x3Cu) {
        D_80144FC2 = 0u;
        if (++D_80144FC1 >= 0x3Cu) {
          if (((u8 *)&D_80144FC0)[0] < 0x63u) {
            D_80144FC1 = 0u;
            ((u8 *)&D_80144FC0)[0] = ((u8 *)&D_80144FC0)[0] + 1u;
          } else {
            D_80144FC1 = 0x3Bu;
            D_80144FC2 = 0x3Bu;
          }
        }
      }
    }
  }

  clock = &primaryCountdownHighState;
  if (*(u32 *)clock != 0u) {
    primaryCountdownFrameState = primaryCountdownFrameState - 1u;
    if ((s8)primaryCountdownFrameState < 0) {
      primaryCountdownFrameState = 0x1Du;
      primaryCountdownLowerState = primaryCountdownLowerState - 1u;
      if ((s8)primaryCountdownLowerState < 0) {
        primaryCountdownLowerState = 0x3Bu;
        primaryCountdownUpperState = primaryCountdownUpperState - 1u;
        if ((s8)primaryCountdownUpperState < 0) {
          if (clock[0] != 0u) {
            primaryCountdownUpperState = 0x3Bu;
            clock[0] = clock[0] - 1u;
          } else {
            primaryCountdownUpperState = 0u;
            primaryCountdownLowerState = 0u;
          }
        }
      }
    }
  }

  clock = &secondaryCountdownHighState;
  if (*(u32 *)clock != 0u) {
    secondaryCountdownFrameState = secondaryCountdownFrameState - 1u;
    if ((s8)secondaryCountdownFrameState < 0) {
      secondaryCountdownFrameState = 0x1Du;
      secondaryCountdownLowerState = secondaryCountdownLowerState - 1u;
      if ((s8)secondaryCountdownLowerState < 0) {
        secondaryCountdownLowerState = 0x3Bu;
        secondaryCountdownUpperState = secondaryCountdownUpperState - 1u;
        if ((s8)secondaryCountdownUpperState < 0) {
          if (clock[0] != 0u) {
            secondaryCountdownUpperState = 0x3Bu;
            clock[0] = clock[0] - 1u;
          } else {
            secondaryCountdownUpperState = 0u;
            secondaryCountdownLowerState = 0u;
          }
        }
      }
    }
  }
}
