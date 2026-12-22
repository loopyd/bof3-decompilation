#include "bof3/bof3.h"

/* Shared gate byte at 0x80143F03: the entry returns immediately while it is
 * nonzero. Shared map row; loaded with an unsigned byte read.
 * @source 0x80143F03 @kind data
 */
extern u8 frontSideRouteState;

/* Shared main-RAM flag bank at 0x80144F28, probed through the shared flag
 * tester with ids 0x4F, 0x51, 0x52 and 0x53.
 * @source 0x80144F28 @kind data
 */
extern u8 exeFlagBank;

/* Shared flag test helper of the main executable. */
/* @source 0x8015B5D4 */
extern s32 testSharedFlagBit(u32 arg0, s32 arg1);

/* Shared state-entry-24 setter of this overlay: stores the state-entry byte
 * 0x24 and the caller's progress byte, then runs the front-end startup helper.
 * @source 0x801F3E54
 */
extern void stateEntry24SetProgress(s8 progress);

/* @source 0x801F3CD4
 * @behavior Entry-24 progress selector of the overlay, called by the shared
 *           game overlay dispatcher at 0x801A884C with two packed argument
 *           words. It returns 0 immediately when the shared gate byte
 *           frontSideRouteState reads nonzero. Otherwise it probes the main-RAM flag
 *           bank 0x80144F28 through testSharedFlagBit: when flag 0x4F reads set, it
 *           checks flag 0x51 and then requires the packed pair (arg0, arg1) to
 *           be (high half of arg0 in 0x11 to 0x13) with arg1 = 0x248000 for
 *           progress 0, or (high half of arg0 in 0x12 to 0x13) with
 *           arg1 = 0xA8000 for progress 2. When flag 0x4F reads clear it checks
 *           flag 0x52: if that reads set, the pair must have high half of arg0
 *           in 0x1A to 0x1B with arg1 = 0x258000, and flag 0x53 then selects
 *           progress 0x10 when set and 0xC when clear; if flag 0x52 reads clear
 *           it checks flag 0x53, requiring the swapped pair arg0 = 0x268000 with
 *           high half of arg1 in 0x24 to 0x25 for progress 0xE when set, or
 *           arg0 = 0x188000 with high half of arg1 in 0x15 to 0x16 for progress
 *           0xA when clear. On a matched pair it calls
 *           stateEntry24SetProgress(progress) and returns 1; any failed gate or
 *           pair check returns 0.
 *
 * Evidence: the range opens on its own prologue and ends on its own jr ra, so
 * it is neither data nor a fragment. stateEntry24SetProgress records this
 * address as its only in-image caller and its own map row fixes the 0x24 state
 * entry; the shared game payload etc/game/00 holds the jal to 0x801F3CD4 from
 * its overlay handler switch at 0x801A884C. The six progress constants match
 * the six even cases of the sibling handler stateResetEffectFlags on the same
 * state/progress pair.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 selectStateEntryProgress(s32 arg0, s32 arg1) {
  if (frontSideRouteState != 0) {
    return 0;
  }
  if (testSharedFlagBit((u32)&exeFlagBank, 0x4F) != 0) {
    if (testSharedFlagBit((u32)&exeFlagBank, 0x51) == 0) {
      if (arg1 != 0x248000) {
        return 0;
      }
      if ((u32)((arg0 >> 16) - 0x11) >= 3) {
        return 0;
      }
      stateEntry24SetProgress(0);
      return 1;
    }
    if (arg1 != 0xA8000) {
      return 0;
    }
    if ((u32)((arg0 >> 16) - 0x12) >= 2) {
      return 0;
    }
    stateEntry24SetProgress(2);
    return 1;
  }
  if (testSharedFlagBit((u32)&exeFlagBank, 0x52) != 0) {
    if (arg1 != 0x258000) {
      return 0;
    }
    if ((u32)((arg0 >> 16) - 0x1A) >= 2) {
      return 0;
    }
    if (testSharedFlagBit((u32)&exeFlagBank, 0x53) != 0) {
      stateEntry24SetProgress(0x10);
    } else {
      stateEntry24SetProgress(0xC);
    }
    return 1;
  }
  if (testSharedFlagBit((u32)&exeFlagBank, 0x53) != 0) {
    if (arg0 != 0x268000) {
      return 0;
    }
    if ((u32)((arg1 >> 16) - 0x24) >= 2) {
      return 0;
    }
    stateEntry24SetProgress(0xE);
    return 1;
  }
  if (arg0 != 0x188000) {
    return 0;
  }
  if ((u32)((arg1 >> 16) - 0x15) >= 2) {
    return 0;
  }
  stateEntry24SetProgress(0xA);
  return 1;
}
