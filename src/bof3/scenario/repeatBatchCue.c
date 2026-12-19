#include "bof3/bof3.h"

extern u8* workPointerCell; /* @source 0x1F800044 @kind unknown */
/* Trail-record size input halfword of the shared main-RAM trail state.
 * @source 0x800E4C1E @kind data */
extern u16 trailSizeInput;

void rebuildTrailHeadings(u8* buffer);
void queueFrontendCue(u32 cue);

/* @source 0x801F7E68
 * @behavior Entry 4 of the twelve-word handler run at 0x801FDDC0 and word 2 of
 * the ten-word run at 0x801FDDC8. It writes 0xC0 to the shared trail size
 * input halfword at 0x800E4C1E and runs the trail rebuild at 0x801F88B8 on the
 * trail buffer base 0x800E48E0 in a bottom-tested loop counted by an unsigned
 * byte against 0x20. It then reads the scratchpad work object's byte at offset
 * 0x06 and, when that byte is non-zero, calls the shared cue dispatcher at
 * 0x8015DF18 with cue 0x203. Finally it re-reads the work pointer and
 * increments the work object's byte at 0x02. Takes no arguments, returns
 * nothing, and its 0x18-byte frame keeps $ra and $s0.
 * @status exact
 * @match 100.00
 * @residual none
 */
void repeatBatchCue(void) {
  u8* work;
  u8 i;

  trailSizeInput = 0xC0;
  i = 0;
  do {
    rebuildTrailHeadings(PSX_PTR(u8, 0x800E48E0u));
    i++;
  } while (i < 0x20);
  if (workPointerCell[6] != 0) {
    queueFrontendCue(0x203);
  }
  work = workPointerCell;
  work[2]++;
}
