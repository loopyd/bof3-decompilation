#include "bof3/bof3.h"

/* Shared state-entry selector byte cleared together with the progress byte on
 * both release arms. Stored with one `sb`.
 * @source 0x801448EB @kind unknown */
extern u8 uiMode;
/* Progress byte of the shared state-entry tuple 0x801448EB..0x801448ED. This
 * body reads it once as a signed byte (`lb`) and stores it with `sb`; the
 * target's other source declares the cell unsigned, so the signed view is
 * taken through this source's pointer cast.
 * @source 0x801448EC @kind unknown */
extern u8 fairyProgress;
/* Shared area status byte, read unsigned with `lbu` and cleared with `sb`.
 * @source 0x80146865 @kind unknown */
extern u8 scenarioWindowState;

void releaseFrontendOverlay(void); /* @source 0x8015C058 */
void func_801BE1B0(u32 arg0);

/* @source 0x801F2C04
 * @behavior Four-state overlay handler keyed by the shared state-entry
 *   progress byte fairyProgress read once as a signed byte through an address
 *   local kept in $s1 across the release call. Progress 0 advances the byte to
 *   1. Progress 1 reads the shared area status byte scenarioWindowState; when it reads
 *   2 the body runs the shared overlay release helper releaseFrontendOverlay, clears
 *   the status byte, clears the state-entry selector uiMode and returns
 *   the progress byte to 0. Progress 10 calls func_801BE1B0(1) and advances the
 *   progress byte to 11. Progress 11 reads the status byte; when it reads 0
 *   the body runs releaseFrontendOverlay and clears uiMode and the progress byte.
 *   Every other progress value leaves the cells untouched. Takes no arguments
 *   and returns nothing; the 0x20-byte frame saves $ra, $s0 and $s1.
 *
 * Name evidence: the shared byte uiMode is the state-entry selector and
 *   fairyProgress the progress byte of the same state-entry tuple cleared by this
 *   target's startStateEntryGate (which stores 0xB into uiMode and 0 or
 *   0xA into fairyProgress) and by the reviewed world area handlers. The body
 *   steps that progress byte and releases the overlay on the area status
 *   gates, and no payload word or in-image `jal` names 0x801F2C04, so its
 *   argument roles stay structural and the name states the described work.
 *
 * Shape and lever evidence: the span opens on its own prologue and closes on
 *   its own `jr $ra` inside the declared 0xE0-byte row, so neither data nor
 *   carve applies. A scan of all 396 extracted payloads under out/binaries for
 *   this exact 224-byte body returned only its own offset 4, so no
 *   byte-identical twin exists and clone is ineligible. The switch branch tree
 *   and the case-1 gate follow the reviewed siblings stateFrontendOffsetSequence
 *   (0x801F2C04 in emi/world04/area186/13) for the signed progress switch and
 *   audioReleaseOverlayProgress (0x801F2C04 in emi/world02/area097/13) for the
 *   progress-1 status gate and release tail; this span's own literals (status
 *   2 at progress 1, status 0 at progress 11) and its extra progress 10 call
 *   to func_801BE1B0(1) are written from its own bytes.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stepStateEntryProgress(void) {
  s8* state;

  state = (s8*)&fairyProgress;
  switch (*state) {
  case 0:
    *state = 1;
    break;
  case 1:
    {
      u8* status;

      status = &scenarioWindowState;
      if (*status == 2) {
        releaseFrontendOverlay();
        *status = 0;
        uiMode = 0;
        *state = 0;
      }
    }
    break;
  case 10:
    func_801BE1B0(1);
    *state = 11;
    break;
  case 11:
    if (scenarioWindowState == 0) {
      releaseFrontendOverlay();
      uiMode = 0;
      *state = 0;
    }
    break;
  }
}
