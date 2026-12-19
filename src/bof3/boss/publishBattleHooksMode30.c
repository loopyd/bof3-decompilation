#include "bof3/bof3.h"

typedef void (*Boss00816Handler)(void);

/* Overlay entrypoints this installer publishes; the first two return void,
 * the third is the overlay's zero-result accessor. */
void initModeProgress30(
    void);
void setupOwner2RecordCopy(
    void);
s32  noopStub3(void);

/* Shared hook slots. 0x801463A4/0x801463A8 are the battle hooks the battle
 * step loads and calls (jalr); 0x801463AC is the third slot of the same trio,
 * written by every boss overlay of this archive family. */
extern Boss00816Handler battleFrontHookState; /* @source 0x801463A4 @kind unknown */
extern Boss00816Handler battleFrontendHookState; /* @source 0x801463A8 @kind unknown */
extern Boss00816Handler D_801463AC; /* @source 0x801463AC @kind unknown */

/* @source 0x800C2184
 * @behavior Publishes this overlay's third handler trio into the shared hook
 * slots: the progress-mode switch 0x800C21C4 (writes scenario progress 0x30)
 * into 0x801463A4, the setup routine 0x800C2210 (initializes owner record 2
 * mode work with argument 2) into 0x801463A8, and the zero-result accessor
 * 0x800C21BC into 0x801463AC; the accessor is stored through the slot type, so
 * its s32 result is never consumed. Reached as one entry of the battle mode
 * table D_800B5108, which the battle engine dispatches by the battle mode byte.
 * @status exact
 * @match 100.00
 * @residual none
 */
void publishBattleHooksMode30(void) {
  battleFrontHookState = initModeProgress30;
  battleFrontendHookState =
      setupOwner2RecordCopy;
  D_801463AC = (Boss00816Handler)noopStub3;
}
