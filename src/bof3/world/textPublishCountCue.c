#include "bof3/world/area00813_internal.h"
void activateFrontendSelection(u8 selection_id, s32 cue_level, s32 cue_shape); /* @source 0x80161C20 */

/* @source 0x801F43C8
 * @behavior formats the masked shared world byte through the local `%d` format
 *           string into the shared UI text buffer, starts action 0x56 on the
 *           selected master, records phase 2 in the shared phase byte and
 *           queues the frontend cue (0xA, 0x64, 8).
 * @status exact
 * @match 100.00
 * @residual none
 */
void textPublishCountCue(void) {
  char* text_buffer;
  u8    value;

  text_buffer = (char*)itemNameStrings;
  value = D_80146867 & 0x7F;
  sprintf(text_buffer, (const char*)dispatchScratchMode, value);
  startFrontendAction(0x56);
  D_80143BB0 = 2;
  activateFrontendSelection(0xA, 0x64, 8);
}
