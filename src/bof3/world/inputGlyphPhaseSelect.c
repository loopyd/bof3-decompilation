#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell published by the front end. The
 * original re-reads the cell after each phase store, so the named cell
 * re-materialises on every access group rather than staying live. */
extern u8* scratchpadWorkPointer; /* @source 0x1F800044 @kind data */

/* Shared pad state and the two pressed-button masks of the main executable,
 * outside this overlay payload. Splat binds them through this target's
 * generated undefined-syms map. */
extern u16 GAME_FRONT_PAD_STATE; /* @source 0x80145AA8 @kind data */
extern u16 confirmPadMaskState; /* @source 0x80145AC2 @kind data */
extern u16 padCancelMaskState; /* @source 0x80145AC4 @kind data */

/* Shared countdown halfword of the front-end state tuple. */
extern u16 frontendCountdownState; /* @source 0x801448EE @kind data */

/* Row-phase triplet of the three glyphs of the overlay banner, inside this
 * overlay payload. The exact draw routine at 0x801F31DC and the exact pointer
 * publisher at 0x801F2D3C read the same three bytes. */
extern u8 D_801F5990[]; /* @source 0x801F5990 @kind data */

/* Sound-cue dispatcher of the main executable, outside this overlay payload. */
void queueFrontendCue(u16 cue); /* @source 0x8015DF18 */

/* Overlay banner draw routine of this target, defined by the exact lift at
 * 0x801F31DC. */
void renderGlyphBannerSelection(s32 x, s32 y);

/* @source 0x801F2D80
 * @behavior Overlay glyph-phase pad handler, the second entry of the step
 *           pointer run based at 0x801F57BC. It loads the work record through
 *           the scratchpad pointer cell 0x1F800044, reads the record word at
 *           0x4C as the phase pointer the exact publisher at 0x801F2D3C stores
 *           there, and keeps the phase byte it points at as the old value.
 *           Pad bit 0x8000 of the shared state GAME_FRONT_PAD_STATE increments that byte
 *           and wraps it to zero once it reaches 9; pad bit 0x2000 decrements
 *           it and wraps a negative signed byte to 8. Both arms re-read the
 *           pointer cell and record word after their store. When the adjusted
 *           phase differs from the retained old value the handler queues sound
 *           cue 0x204 through queueFrontendCue. It then re-reads the pad state: the
 *           confirm mask confirmPadMaskState queues cue 0x205, copies the current phase
 *           byte into the glyph row-phase table D_801F5990 at the glyph index
 *           held in record byte 6, stores 1 into the shared countdown halfword
 *           frontendCountdownState and adds one to record byte 1; otherwise the cancel mask
 *           padCancelMaskState queues cue 0x206, stores 0xFF into frontendCountdownState and adds
 *           two to record byte 1. Every path ends by reloading the work record
 *           and calling the banner draw routine renderGlyphBannerSelection with
 *           the shared halfwords at 0x2E and 0x30. Takes no arguments, returns
 *           nothing and keeps a 0x18-byte frame holding only the return
 *           address at 0x10.
 *
 * Name evidence: GAME_FRONT_PAD_STATE is the shared pad state and confirmPadMaskState /
 * padCancelMaskState the confirm and cancel masks used by the sibling pad handlers
 * statePadConfirmCancel and stepSelectorPadRow; the record word at 0x4C is the
 * selected glyph phase pointer published by the exact handler at 0x801F2D3C,
 * and D_8015990 is the glyph row-phase triplet read by the exact
 * renderGlyphBannerSelection. The body therefore selects and commits the row
 * phase of the record's selected glyph from pad input.
 * @status exact
 * @match 100.00
 * @residual none
 */
void inputGlyphPhaseSelect(void) {
  u8* phase;
  u16 pad;
  u16 buttons;
  u8 oldPhase;

  pad = GAME_FRONT_PAD_STATE;
  phase = *(u8**)(scratchpadWorkPointer + 0x4C);
  oldPhase = *phase;
  if (pad & 0x8000) {
    *phase = (u8)(oldPhase + 1);
    phase = *(u8**)(scratchpadWorkPointer + 0x4C);
    if (*phase >= 9) {
      *phase = 0;
    }
  }
  if (GAME_FRONT_PAD_STATE & 0x2000) {
    u8* p;

    p = *(u8**)(scratchpadWorkPointer + 0x4C);
    *p = (u8)(*p - 1);
    p = *(u8**)(scratchpadWorkPointer + 0x4C);
    if ((s8)*p < 0) {
      *p = 8;
    }
  }
  if (oldPhase != **(u8**)(scratchpadWorkPointer + 0x4C)) {
    queueFrontendCue(0x204);
  }
  buttons = GAME_FRONT_PAD_STATE;
  if (buttons & confirmPadMaskState) {
    queueFrontendCue(0x205);
    D_801F5990[scratchpadWorkPointer[6]] =
        **(u8**)(scratchpadWorkPointer + 0x4C);
    frontendCountdownState = 1;
    scratchpadWorkPointer[1] = (u8)(scratchpadWorkPointer[1] + 1);
  } else if (buttons & padCancelMaskState) {
    u8* rec;

    queueFrontendCue(0x206);
    rec = scratchpadWorkPointer;
    frontendCountdownState = 0xFF;
    rec[1] = (u8)(rec[1] + 2);
  }
  {
    u8* rec;

    rec = scratchpadWorkPointer;
    renderGlyphBannerSelection(*(s16*)(rec + 0x2E), *(s16*)(rec + 0x30));
  }
}
