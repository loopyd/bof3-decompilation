#include "bof3/bof3.h"

/* Shared state-entry byte at 0x801448EB. The original computes the main-RAM
 * flag bank 0x80144F28 as this byte's address plus 0x63D.
 * @source 0x801448EB @kind data
 */
extern u8 uiMode;

/* Shared signed progress byte at 0x801448EC that the switch dispatches on. */
/* @source 0x801448EC @kind data */
extern s8 fairyProgress;

/* Shared effect-bank stepper of the main executable. */
/* @source 0x801BE1B0 */
extern void func_801BE1B0(u32 arg0);

/* Shared scenario flag set helper of the main executable: called with the
 * main-RAM flag bank and the flag id to set.
 * @source 0x8015B580
 */
extern void setSharedFlagBit(void* arg0, u8 bit_index);

/* Shared scenario flag clear helper of the main executable: called with the
 * same flag bank and the flag id to clear.
 * @source 0x8015B5A8
 */
extern void clearSharedFlagBit(void* arg0, u8 bit_index);

/* @source 0x801F3B4C
 * @behavior Overlay progress cleanup handler, referenced as a handler word by
 *           the shared game overlay tables. It switches on the signed progress
 *           byte fairyProgress and handles only the six even progress values.
 *           Progress 0, 2, 0xA, 0xC, 0xE and 0x10 step the shared effect bank
 *           through func_801BE1B0 with ids 0 through 5 respectively, clear the
 *           shared state-entry byte uiMode and progress byte fairyProgress,
 *           and then set or clear the main-RAM flag bank 0x80144F28 word pair
 *           0x51/0x52/0x53: progress 0 sets 0x51; progress 2 clears 0x51;
 *           progress 0xA sets 0x52 then clears 0x53; progress 0xC clears
 *           0x52 then sets 0x53; progress 0xE sets both 0x52 and 0x53;
 *           progress 0x10 clears both 0x52 and 0x53. The flag bank argument is
 *           the original's own state-entry address plus 0x63D, which is the
 *           bank base 0x80144F28. Every other progress value returns without
 *           touching the shared state. Takes no arguments and returns nothing.
 *
 * Evidence: the range opens on its own prologue and ends on its own jr ra, so
 * it is neither data nor a fragment. Its 17-word jump table at 0x801F2C04 maps
 * only slots 0, 2, 10, 12, 14 and 16 to arms and the rest to the shared
 * epilogue. The sibling releaseFrontendSetProgress switches on the same
 * fairyProgress progress byte and passes progress + 0x63C to the same flag set
 * helper; stepSeedingRequestingOff and runModeBitSelector name setSharedFlagBit
 * the shared scenario flag set helper and clearSharedFlagBit the clear helper;
 * stateTableCallsReset identifies the shared work cells and flag helpers.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateResetEffectFlags(void) {
  u8* state;

  switch (fairyProgress) {
  case 0:
    func_801BE1B0(0);
    state = &uiMode;
    *state = 0;
    fairyProgress = 0;
    setSharedFlagBit(state + 0x63D, 0x51);
    break;
  case 2:
    func_801BE1B0(1);
    state = &uiMode;
    *state = 0;
    fairyProgress = 0;
    clearSharedFlagBit(state + 0x63D, 0x51);
    break;
  case 0xA:
    func_801BE1B0(2);
    state = &uiMode;
    *state = 0;
    fairyProgress = 0;
    setSharedFlagBit(state + 0x63D, 0x52);
    clearSharedFlagBit(state + 0x63D, 0x53);
    break;
  case 0xC:
    func_801BE1B0(3);
    state = &uiMode;
    *state = 0;
    fairyProgress = 0;
    clearSharedFlagBit(state + 0x63D, 0x52);
    setSharedFlagBit(state + 0x63D, 0x53);
    break;
  case 0xE:
    func_801BE1B0(4);
    state = &uiMode;
    *state = 0;
    fairyProgress = 0;
    setSharedFlagBit(state + 0x63D, 0x52);
    setSharedFlagBit(state + 0x63D, 0x53);
    break;
  case 0x10:
    func_801BE1B0(5);
    state = &uiMode;
    *state = 0;
    fairyProgress = 0;
    clearSharedFlagBit(state + 0x63D, 0x52);
    clearSharedFlagBit(state + 0x63D, 0x53);
    break;
  }
}
