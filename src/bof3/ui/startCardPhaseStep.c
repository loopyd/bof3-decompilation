#include "bof3/bof3.h"

/* Cue dispatcher of the main executable. */
extern void queueFrontendCue(u16 cue); /* @source 0x8015DF18 @kind function */

/* Frontend mode byte of the main executable; 2 marks the frontend busy. */
extern u8 D_80143BB0; /* @source 0x80143BB0 @kind data */

/* Overlay phase byte and selected record ordinal. */
extern u8 D_801DB0C4; /* @source 0x801DB0C4 @kind data */
extern u8 D_801DB0B4; /* @source 0x801DB0B4 @kind data */

/* Overlay halfword field cleared to 0xF0 on entry. */
extern u16 D_801DB0C8; /* @source 0x801DB0C8 @kind data */

/* Step group of this overlay. */
extern u8 overlayStepGroupState; /* @source 0x801F294C @kind data */
extern u8 D_801F294D; /* @source 0x801F294D @kind data */

/* @source 0x801D5E30
 * @behavior First handler of the byte-1 action substep run at 0x801DAE00. It
 *           returns while the frontend mode byte 0x80143BB0 reads 2. Otherwise
 *           it queues cue 0x102 through queueFrontendCue, sets the overlay phase
 *           byte 0x801DB0C4 to 4, clears the selected record ordinal at
 *           0x801DB0B4, writes 0xF0 into the halfword at 0x801DB0C8 and
 *           advances the byte-1 step index at 0x801F294D by one. It takes no
 *           arguments and returns nothing.
 * @status exact
 * @match 100.00
 * @residual none
 */
void startCardPhaseStep(void) {
  u8 step;

  if (D_80143BB0 == 2) {
    return;
  }
  queueFrontendCue(0x102);
  D_801DB0C4 = 4;
  step = D_801F294D;
  D_801DB0B4 = 0;
  D_801DB0C8 = 0xF0;
  D_801F294D = step + 1;
}
