#include "bof3/bof3.h"

/* Shared battle cells this dispatcher reads and raises. 0x801EB6B2, 0x801EB7CA
 * and 0x801EB8E2 are the presence halfwords of the enemy work records one
 * 0x118-byte record stride apart, and the 0x4000 bit of each selects the flag
 * bits raised here; 0x80146328 is the shared battle flag byte the sibling lifts
 * of this overlay raise and 0x801462ED the phase flag byte five above the shared
 * battle flag halfword 0x801462E8. */
extern u16 enemyStatusFlagTable; /* @source 0x801EB6B2 @kind unknown */
extern u16 D_801EB7CA; /* @source 0x801EB7CA @kind unknown */
extern u16 D_801EB8E2; /* @source 0x801EB8E2 @kind unknown */
extern u8 battleStateFlags;  /* @source 0x80146328 @kind unknown */
extern u8 battlePhaseFlagState;  /* @source 0x801462ED @kind unknown */

/* Overlay mode starter startOverlayMode (0x800C2AA4) of this payload: mode 5
 * runs it unconditionally and mode 0 runs it once the battle flag byte is
 * non-zero. */
void startOverlayMode(void);

/* @source 0x800C2714
 * @behavior Overlay mode dispatcher, the third member of the handler trio the
 *           exact installer publishBattleHooks21 publishes into the shared battle
 *           hook slot 0x801463AC; no jal in this payload reaches it and the
 *           installer's store is the only word naming it. It
 *           masks its argument with 0xFF and switches through the six-entry jump
 *           table at 0x800C1834; modes 1, 2, 3 and 4 fall straight to the one
 *           return and every path returns zero. Mode 0 raises bit 0x2 of the
 *           shared battle flag byte 0x80146328 while bit 0x4000 of the enemy
 *           work record halfword 0x801EB6B2 is set, raises bit 0x2 of both the
 *           phase flag byte 0x801462ED and 0x80146328 while the next record's
 *           halfword 0x801EB7CA holds that bit, and raises bit 0x1 of both while
 *           the third record's halfword 0x801EB8E2 holds it; once any of those
 *           arms left 0x80146328 non-zero it runs the overlay mode starter
 *           startOverlayMode. Mode 5 runs startOverlayMode with no test.
 *           Same body as the sibling dispatchers 0x800C214C and 0x800C2430 of
 *           this overlay, which differ only in the six-entry jump table base
 *           their own switch emits. The switch emits the six-entry `.rodata`
 *           jump table the original links at 0x800C1834 inside the payload's
 *           leading table data, which the splat map reads as the
 *           selectorCaseTargets textbin row, so target.toml carries that address
 *           as a reviewed section placement for this function.
 *           Each flag arm loads the byte it raises through its own local
 *           pointer and keeps the shared battle flag byte direct, which is
 *           the load and store order the original emits.
 * @status exact
 * @match 100.00
 * @residual none
 */
s32 raiseModeFlags3(u8 mode) {
  switch (mode) {
  case 0:
    if ((enemyStatusFlagTable & 0x4000) != 0) {
      u8* battle_flags;
      u8 battle_value;

      battle_flags = &battleStateFlags;
      battle_value = *battle_flags | 0x2;
      *battle_flags = battle_value;
    }
    if ((D_801EB7CA & 0x4000) != 0) {
      u8* phase_flags;
      u8 phase_value;
      u8 battle_value;

      phase_flags = &battlePhaseFlagState;
      phase_value = *phase_flags | 0x2;
      battle_value = battleStateFlags | 0x2;
      *phase_flags = phase_value;
      battleStateFlags = battle_value;
    }
    if ((D_801EB8E2 & 0x4000) != 0) {
      u8* phase_flags;
      u8 phase_value;
      u8 battle_value;

      phase_flags = &battlePhaseFlagState;
      phase_value = *phase_flags | 0x1;
      battle_value = battleStateFlags | 0x1;
      *phase_flags = phase_value;
      battleStateFlags = battle_value;
    }
    if (battleStateFlags != 0) {
      startOverlayMode();
    }
    break;
  case 1:
    break;
  case 2:
    break;
  case 3:
    break;
  case 4:
    break;
  case 5:
    startOverlayMode();
    break;
  }
  return 0;
}
