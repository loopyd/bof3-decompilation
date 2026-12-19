#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell. */
/* @source 0x1F800044 @kind data */
extern u8* scratchpadWorkPointer;

extern void
renderScrolledBackgroundTiled(
    s32 offset);
void renderRadialRingBurst(void);

/* @source 0x801F2CE0
 * @behavior Overlay step hook: takes no arguments and returns no value. It
 *           reads the signed work-record word at offset 0x38 of the record
 *           published at scratchpad pointer cell 0x1F800044. When that value is
 *           at least 0x101 it calls the radial ring burst drawer at 0x801F36DC
 *           without changing the work word; when it lies from 0x81 through
 *           0x100 it calls the burst drawer, reloads the work-record pointer
 *           and adds 2 to the word; below 0x81 it adds 1 when the value is
 *           below 0x61 and adds 2 otherwise. It then reloads the work-record
 *           pointer and passes the word as the vertical offset to the scrolled
 *           background drawer at 0x801F2E80. The 0x18-byte frame keeps $ra at
 *           0x10 across the calls and the body has one exit through $ra.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateBackgroundScrollStep(void) {
  s32 value;

  value = *(s32*)(scratchpadWorkPointer + 0x38);
  if (value >= 0x101) {
    renderRadialRingBurst();
  } else if (value >= 0x81) {
    renderRadialRingBurst();
    *(s32*)(scratchpadWorkPointer + 0x38) =
        *(s32*)(scratchpadWorkPointer + 0x38) + 2;
  } else if (value < 0x61) {
    *(s32*)(scratchpadWorkPointer + 0x38) = value + 1;
  } else {
    *(s32*)(scratchpadWorkPointer + 0x38) = value + 2;
  }
  renderScrolledBackgroundTiled(*(s32*)(scratchpadWorkPointer + 0x38));
}
