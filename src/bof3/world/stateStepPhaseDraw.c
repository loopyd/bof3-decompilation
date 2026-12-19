#include "bof3/bof3.h"

/* Scratchpad work-record pointer cell at 0x1F800044. */
extern u8* D_1F800044; /* @source 0x1F800044 @kind data */

/* Overlay panel colour and phase table at 0x801F412C. The first twelve bytes
 * are the unsigned panel colour values this handler walks in overlapping
 * four-byte windows, and entry 8 at 0x801F4134 is the zero marker that
 * restarts the overlay cycle. */
extern u8 panelColourTable[]; /* @source 0x801F412C @kind table */

/* Overlay rotated panel grid draw routine at 0x801F3030, lifted in this
 * target. It takes one signed mode argument used as the panel tint. */
void renderRotatedPanelGrid(s32 mode);

/* Overlay draw-area move packet emitter at 0x801F3850, lifted in this target. */
void emitMoveOffsetHalf(void);

/* @source 0x801F2E48
 * @behavior Entry 4 of the state dispatch table at 0x801F4138 of the shared
 *           work-byte-2 dispatcher 0x801F2C04. It first loads the scratch work
 *           record through the scratchpad pointer cell 0x1F800044 and
 *           advances its counter byte +0x09 by one. It then walks the twelve
 *           byte panel table at 0x801F412C in up to nine overlapping
 *           four-byte windows starting at byte 0: a zero lead byte skips to
 *           the next window, while a nonzero lead byte is decreased by two
 *           and stored, followed by a break unless the new unsigned byte is
 *           below 0x61; the next two bytes of the window take the same
 *           decrement and threshold break, and the fourth byte is decreased by
 *           two and stored before the walk stops. It then reloads the work
 *           record and passes the record counter byte +0x09 to the overlay
 *           rotated panel grid draw routine at 0x801F3030 when that byte is
 *           below 0x61 and the constant 0x60 otherwise. It advances the work
 *           record byte +0x0A by four, masks it to 0x3F and calls the
 *           draw-area move packet emitter 0x801F3850. Finally, when panel
 *           table entry 8 reads zero it reloads the work record, resets its
 *           counter byte +0x09 to 0x60, and then reloads the record again to
 *           advance its dispatch state byte +0x02 by one. Takes no arguments
 *           and returns nothing; its 0x18-byte frame keeps only $ra at +0x10.
 * @status exact
 * @match 100.00
 * @residual none
 */
void stateStepPhaseDraw(void) {
  s32 i;
  s32 arg;
  s32 v;

  D_1F800044[9]++;
  for (i = 0; i < 9; i++) {
    if (panelColourTable[i] == 0) {
      continue;
    }
    panelColourTable[i] = panelColourTable[i] - 2;
    if (panelColourTable[i] >= 0x61) {
      break;
    }
    panelColourTable[i + 1] = panelColourTable[i + 1] - 2;
    if (panelColourTable[i + 1] >= 0x61) {
      break;
    }
    panelColourTable[i + 2] = panelColourTable[i + 2] - 2;
    if (panelColourTable[i + 2] >= 0x61) {
      break;
    }
    panelColourTable[i + 3] = panelColourTable[i + 3] - 2;
    break;
  }
  v = D_1F800044[9];
  arg = 0x60;
  if (v < 0x61) {
    arg = v;
  }
  renderRotatedPanelGrid(arg);
  D_1F800044[0xA] += 4;
  D_1F800044[0xA] &= 0x3F;
  emitMoveOffsetHalf();
  if (panelColourTable[8] == 0) {
    D_1F800044[9] = 0x60;
    D_1F800044[2]++;
  }
}
